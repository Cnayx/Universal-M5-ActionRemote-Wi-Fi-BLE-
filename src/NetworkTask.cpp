// ===================================================================
//  NetworkTask.cpp — the Core 0 network task (Phase 2).
//
//  Additions over Phase 1:
//
//  1) RADIO MANAGER — strict Wi-Fi/BLE coexistence. The ESP32 pays
//     heavy RAM/thermal penalties running both radios, so exactly one
//     is up at any time:
//       -> BLE camera active  : Wi-Fi torn down (WiFi.mode(WIFI_OFF)
//          stops+deinits the Wi-Fi driver), NimBLE initialized.
//       -> Wi-Fi camera active: NimBLEDevice::deinit(true) reclaims
//          the BLE stack's RAM completely, Wi-Fi STA restarted.
//
//  2) NON-BLOCKING CONNECT PHASES — handleCommand() never blocks:
//       Wi-Fi : WiFi.begin() is fired and the link is polled each
//               task tick (WifiJoin phase) until up or timeout.
//       BLE   : driver's async trio; a 10 s scan costs the loop
//               nothing, and SwitchCamera/Disconnect abort it
//               instantly via abortConnect().
//     Commands are therefore always consumed within one 50 ms tick.
//
//  As in Phase 1: queues + POD snapshots are the only IPC; blocking
//  I/O (HTTP requests, GATT connect) stalls only this Core 0 task.
// ===================================================================
#include "NetworkTask.h"

#include <NimBLEDevice.h>
#include <WiFi.h>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include <cstdio>
#include <memory>

#include "AppConfig.h"
#include "CameraFactory.h"

namespace {

QueueHandle_t s_cmdQueue    = nullptr;
QueueHandle_t s_statusQueue = nullptr;

// ---- NetTask-private state (never touched from Core 1) -------------
std::unique_ptr<ActionCamera> s_camera;
ConnState s_conn       = ConnState::Disconnected;
uint32_t  s_lastPollMs = 0;
uint8_t   s_pollMisses = 0;

// Consecutive failed polls tolerated before declaring the link dead.
constexpr uint8_t kMaxPollMisses = 3;

// ---- Radio manager ---------------------------------------------------
enum class Radio : uint8_t { Off, Wifi, Ble };
Radio s_radio = Radio::Off;

void radioEnsure(Transport want) {
    const Radio target = (want == Transport::Ble) ? Radio::Ble : Radio::Wifi;
    if (s_radio == target) {
        return;
    }

    // Tear down whichever radio is currently up.
    if (s_radio == Radio::Wifi) {
        WiFi.disconnect(/*wifioff=*/true, /*eraseap=*/true);
        WiFi.mode(WIFI_OFF);  // stops and deinits the Wi-Fi driver
        log_i("radio: Wi-Fi down");
    } else if (s_radio == Radio::Ble) {
        NimBLEDevice::deinit(/*clearAll=*/true);  // reclaims BLE RAM
        log_i("radio: BLE down");
    }

    // Bring up the requested one.
    if (target == Radio::Ble) {
        NimBLEDevice::init("");
        log_i("radio: BLE up");
    } else {
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(false);  // shutter latency > power draw
        log_i("radio: Wi-Fi up");
    }
    s_radio = target;
}

// ---- Status publishing ----------------------------------------------
CamStatus makeStatus() {
    CamStatus st{};
    st.conn       = s_conn;
    st.model      = s_camera->model();
    st.recording  = s_camera->isRecording();
    st.batteryPct = CamStatus::kBatteryUnknown;
    if (s_camera->transport() == Transport::WifiAp) {
        st.rssi = (WiFi.status() == WL_CONNECTED)
                      ? static_cast<int8_t>(WiFi.RSSI())
                      : 0;
    } else {
        st.rssi = s_camera->linkRssi();
    }
    snprintf(st.camName, sizeof(st.camName), "%s", s_camera->name());
    return st;
}

// Non-blocking publish. If the UI lagged and the queue is full, drop
// the OLDEST snapshot — the UI only ever wants the freshest truth.
void publish(const CamStatus& st) {
    if (xQueueSend(s_statusQueue, &st, 0) != pdTRUE) {
        CamStatus scratch;
        xQueueReceive(s_statusQueue, &scratch, 0);
        xQueueSend(s_statusQueue, &st, 0);
    }
}

// ---- Connect phase machine (non-blocking) ----------------------------
enum class Phase : uint8_t { Idle, WifiJoin, BleConnect };
Phase    s_phase        = Phase::Idle;
uint32_t s_phaseStartMs = 0;

void abortConnectPhase() {
    if (s_phase == Phase::BleConnect) {
        s_camera->abortConnect();  // stops the scan / drops the client
    } else if (s_phase == Phase::WifiJoin) {
        WiFi.disconnect();
    }
    s_phase = Phase::Idle;
}

void failConnect() {
    s_phase = Phase::Idle;
    s_conn  = ConnState::ErrorTimeout;
    publish(makeStatus());
}

void connected() {
    s_phase      = Phase::Idle;
    s_conn       = ConnState::Connected;
    s_pollMisses = 0;
    s_lastPollMs = 0;  // force an immediate first poll
    publish(makeStatus());
}

void startConnect(uint32_t nowMs) {
    if (s_conn == ConnState::Connected) {
        return;
    }
    abortConnectPhase();  // restart-safe
    radioEnsure(s_camera->transport());

    s_conn = ConnState::Connecting;
    publish(makeStatus());  // UI shows CONNECTING immediately

    if (s_camera->transport() == Transport::WifiAp) {
        WiFi.begin(s_camera->ssid(), s_camera->password());
        s_phase = Phase::WifiJoin;
    } else {
        if (!s_camera->beginConnect()) {
            failConnect();
            return;
        }
        s_phase = Phase::BleConnect;
    }
    s_phaseStartMs = nowMs;
}

void tickConnectPhase(uint32_t nowMs) {
    switch (s_phase) {
        case Phase::Idle:
            break;

        case Phase::WifiJoin:
            if (WiFi.status() == WL_CONNECTED) {
                // Link is up; the driver handshake is quick, bounded
                // HTTP (kHttpTimeoutMs) and legal to run inline here.
                if (s_camera->connect()) {
                    connected();
                } else {
                    WiFi.disconnect();
                    failConnect();
                }
            } else if (nowMs - s_phaseStartMs >=
                       cfg::net::kWifiConnectTimeoutMs) {
                WiFi.disconnect();
                failConnect();
            }
            break;

        case Phase::BleConnect:
            switch (s_camera->tickConnect()) {
                case ConnectResult::Pending:
                    if (nowMs - s_phaseStartMs >=
                        cfg::ble::kOverallConnectTimeoutMs) {
                        s_camera->abortConnect();
                        failConnect();
                    }
                    break;
                case ConnectResult::Success:
                    connected();
                    break;
                case ConnectResult::Failed:
                    failConnect();
                    break;
            }
            break;
    }
}

// ---- Periodic status poll --------------------------------------------
void doPoll() {
    const bool linkUp =
        (s_camera->transport() == Transport::WifiAp)
            ? (WiFi.status() == WL_CONNECTED)
            : s_camera->isLinkUp();
    if (!linkUp) {
        s_conn = ConnState::ErrorTimeout;
        publish(makeStatus());
        return;
    }

    CamStatus st = makeStatus();
    if (s_camera->pollStatus(st)) {
        s_pollMisses = 0;
        st.conn = s_conn;  // driver fills payload; we own conn/rssi
        publish(st);
    } else if (++s_pollMisses >= kMaxPollMisses) {
        s_conn = ConnState::ErrorTimeout;
        publish(makeStatus());
    }
    // A single miss is tolerated silently: GoPro's httpd in particular
    // drops the odd request while writing to SD.
}

// ---- Command handling (never blocks) ----------------------------------
void handleCommand(const CamCommand& cmd, uint32_t nowMs) {
    switch (cmd.type) {
        case CamCmdType::Connect:
            startConnect(nowMs);
            break;

        case CamCmdType::Disconnect:
            abortConnectPhase();
            s_camera->disconnect();
            if (s_camera->transport() == Transport::WifiAp) {
                WiFi.disconnect();
            }
            s_conn = ConnState::Disconnected;
            publish(makeStatus());
            break;

        case CamCmdType::ToggleRecord:
            if (s_conn != ConnState::Connected) {
                break;  // UI already shows the non-connected state
            }
            s_camera->toggleRecord();
            publish(makeStatus());
            break;

        case CamCmdType::SwitchCamera: {
            // Abort any in-flight scan/join FIRST (mandate: BtnB must
            // cancel a running BLE scan immediately).
            abortConnectPhase();
            s_camera->disconnect();

            auto next = factory::create(cmd.target);
            if (next) {
                // Old driver is destroyed HERE — its destructor drops
                // GATT clients while the BLE stack is still up. Only
                // then may the radio manager switch/deinit radios.
                s_camera = std::move(next);
            }
            radioEnsure(s_camera->transport());

            s_conn = ConnState::Disconnected;
            publish(makeStatus());
            break;
        }

        case CamCmdType::SwitchMode:
            if (s_conn != ConnState::Connected) {
                break;
            }
            s_camera->switchMode();  // no-op on drivers without payloads
            publish(makeStatus());
            break;

        case CamCmdType::PowerOff:
            if (s_conn != ConnState::Connected) {
                break;
            }
            if (s_camera->powerOff()) {
                // The camera is going down — drop the session locally
                // instead of waiting for the poll-miss escalation.
                s_camera->disconnect();
                if (s_camera->transport() == Transport::WifiAp) {
                    WiFi.disconnect();
                }
                s_conn = ConnState::Disconnected;
            }
            publish(makeStatus());
            break;

        case CamCmdType::PollStatus:
            if (s_conn == ConnState::Connected) {
                doPoll();
            }
            break;
    }
}

void netTaskEntry(void*) {
    publish(makeStatus());  // seed the UI with the boot state

    for (;;) {
        // Block on the command queue with a short timeout: commands are
        // handled with ~0 latency, and the timeout doubles as the tick
        // for the phase machine and the periodic poll. No busy-waiting.
        CamCommand cmd;
        const bool gotCmd =
            xQueueReceive(s_cmdQueue, &cmd, pdMS_TO_TICKS(50)) == pdTRUE;

        const uint32_t now = millis();
        if (gotCmd) {
            handleCommand(cmd, now);
        }

        tickConnectPhase(now);

        if (s_conn == ConnState::Connected &&
            now - s_lastPollMs >= cfg::net::kStatusPollPeriodMs) {
            s_lastPollMs = now;
            doPoll();
        }
    }
}

}  // namespace

namespace net {

bool start() {
    s_cmdQueue    = xQueueCreate(cfg::ipc::kCmdQueueLen, sizeof(CamCommand));
    s_statusQueue = xQueueCreate(cfg::ipc::kStatusQueueLen, sizeof(CamStatus));
    if (s_cmdQueue == nullptr || s_statusQueue == nullptr) {
        return false;
    }

    s_camera = factory::create(CameraModel::GoPro);
    if (!s_camera) {
        return false;
    }

    return xTaskCreatePinnedToCore(netTaskEntry, cfg::task::kNetName,
                                   cfg::task::kNetStackBytes, nullptr,
                                   cfg::task::kNetPriority, nullptr,
                                   cfg::task::kNetCore) == pdPASS;
}

bool sendCommand(const CamCommand& cmd) {
    return xQueueSend(s_cmdQueue, &cmd,
                      pdMS_TO_TICKS(cfg::ipc::kCmdEnqueueTimeoutMs)) == pdTRUE;
}

bool receiveStatus(CamStatus& out) {
    bool got = false;
    CamStatus st;
    // Drain everything pending; keep only the freshest snapshot.
    while (xQueueReceive(s_statusQueue, &st, 0) == pdTRUE) {
        out = st;
        got = true;
    }
    return got;
}

}  // namespace net
