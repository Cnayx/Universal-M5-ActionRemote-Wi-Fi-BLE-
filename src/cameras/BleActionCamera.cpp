#include "cameras/BleActionCamera.h"

#include <esp32-hal-log.h>

#include <cstdio>
#include <cstring>

#include "AppConfig.h"

namespace {

// std::atomic<uint8_t> <-> Phase helpers keep the code readable.
template <typename P>
uint8_t raw(P p) { return static_cast<uint8_t>(p); }

}  // namespace

BleActionCamera::BleActionCamera(const char* serviceUuid,
                                 const char* writeCharUuid,
                                 const char* notifyCharUuid)
    : m_serviceUuid(serviceUuid),
      m_writeCharUuid(writeCharUuid),
      m_notifyCharUuid(notifyCharUuid) {}

BleActionCamera::~BleActionCamera() {
    // Direct teardown (no virtual dispatch in a destructor): make sure
    // the NimBLE host task can never call back into a dead object, and
    // release the client before the radio manager deinits the stack.
    teardownLink();
}

// ---------------------------------------------------------------------
// Async connect: NetTask side
// ---------------------------------------------------------------------
bool BleActionCamera::beginConnect() {
    if (!NimBLEDevice::isInitialized()) {
        log_e("BLE stack not initialized (radio manager bug?)");
        return false;
    }
    teardownLink();  // idempotent restart safety

    m_phase.store(raw(Phase::Scanning), std::memory_order_release);

    NimBLEScan* scan = NimBLEDevice::getScan();
    scan->setScanCallbacks(this, false);
    scan->setActiveScan(true);
    if (!scan->start(cfg::ble::kScanTimeoutMs, false, true)) {
        m_phase.store(raw(Phase::Failed), std::memory_order_release);
        return false;
    }
    return true;
}

ConnectResult BleActionCamera::tickConnect() {
    switch (static_cast<Phase>(m_phase.load(std::memory_order_acquire))) {
        case Phase::Scanning:
            return ConnectResult::Pending;  // host task will advance us

        case Phase::Found:
            // GATT connect + discovery: bounded by kConnectTimeoutMs,
            // executed here in NetTask context (never in a callback).
            if (establishLink()) {
                m_phase.store(raw(Phase::Idle), std::memory_order_release);
                return ConnectResult::Success;
            }
            teardownLink();
            return ConnectResult::Failed;

        case Phase::Failed:
            teardownLink();
            return ConnectResult::Failed;

        case Phase::Idle:
        default:
            // tickConnect() without beginConnect() — treat as failure.
            return ConnectResult::Failed;
    }
}

void BleActionCamera::abortConnect() {
    teardownLink();
}

// ---------------------------------------------------------------------
// Scan callbacks: NimBLE host task side
// ---------------------------------------------------------------------
void BleActionCamera::onResult(const NimBLEAdvertisedDevice* adv) {
    if (m_phase.load(std::memory_order_acquire) != raw(Phase::Scanning)) {
        return;
    }
    if (!adv->isAdvertisingService(NimBLEUUID(m_serviceUuid))) {
        return;
    }
    // Write the address BEFORE publishing the Found phase: the
    // release/acquire pair makes it visible to NetTask.
    m_target = adv->getAddress();
    m_phase.store(raw(Phase::Found), std::memory_order_release);
    NimBLEDevice::getScan()->stop();
}

void BleActionCamera::onScanEnd(const NimBLEScanResults& results,
                                int reason) {
    (void)results;
    (void)reason;
    // Only a timeout while still scanning is a failure; if we stopped
    // the scan ourselves after a match, the phase is already Found.
    uint8_t expected = raw(Phase::Scanning);
    m_phase.compare_exchange_strong(expected, raw(Phase::Failed),
                                    std::memory_order_acq_rel);
}

// ---------------------------------------------------------------------
// Link establishment / teardown: NetTask side
// ---------------------------------------------------------------------
bool BleActionCamera::establishLink() {
    m_client = NimBLEDevice::createClient();
    if (m_client == nullptr) {
        return false;
    }
    m_client->setConnectTimeout(cfg::ble::kConnectTimeoutMs);

    if (!m_client->connect(m_target)) {
        log_w("%s: GATT connect failed", name());
        return false;
    }

    NimBLERemoteService* svc =
        m_client->getService(NimBLEUUID(m_serviceUuid));
    if (svc == nullptr) {
        log_w("%s: service not found", name());
        return false;
    }

    m_writeChar = svc->getCharacteristic(NimBLEUUID(m_writeCharUuid));
    NimBLERemoteCharacteristic* tx =
        svc->getCharacteristic(NimBLEUUID(m_notifyCharUuid));
    if (m_writeChar == nullptr || tx == nullptr) {
        log_w("%s: characteristics not found", name());
        return false;
    }

    if (tx->canNotify()) {
        // Callback runs on the NimBLE host task; it only copies raw
        // bytes into our fixed buffer (no String, no allocation).
        const bool subscribed = tx->subscribe(
            true,
            [this](NimBLERemoteCharacteristic* /*chr*/, uint8_t* data,
                   size_t len, bool /*isNotify*/) {
                handleNotify(data, len);
            });
        if (!subscribed) {
            log_w("%s: TX subscribe failed", name());
            return false;
        }
    }

    log_i("%s: BLE link established", name());
    return true;
}

void BleActionCamera::teardownLink() {
    if (NimBLEDevice::isInitialized()) {
        NimBLEScan* scan = NimBLEDevice::getScan();
        scan->stop();
        scan->setScanCallbacks(nullptr);
    }
    if (m_client != nullptr) {
        if (m_client->isConnected()) {
            m_client->disconnect();
        }
        NimBLEDevice::deleteClient(m_client);
        m_client = nullptr;
    }
    m_writeChar = nullptr;
    m_phase.store(raw(Phase::Idle), std::memory_order_release);
}

// ---------------------------------------------------------------------
// Session / commands
// ---------------------------------------------------------------------
void BleActionCamera::disconnect() {
    teardownLink();
    m_recording = false;
}

bool BleActionCamera::writeCommand(const uint8_t* data, size_t len) {
    if (m_client == nullptr || !m_client->isConnected() ||
        m_writeChar == nullptr) {
        return false;
    }
    return m_writeChar->writeValue(data, len, writeNeedsResponse());
}

bool BleActionCamera::startRecording() {
    size_t len = 0;
    const uint8_t* payload = recStartPayload(len);
    return writeCommand(payload, len);
}

bool BleActionCamera::stopRecording() {
    size_t len = 0;
    const uint8_t* payload = recStopPayload(len);
    return writeCommand(payload, len);
}

bool BleActionCamera::pollStatus(CamStatus& out) {
    if (!isLinkUp()) {
        return false;
    }
    // Telemetry parsing is protocol work: subclasses override this,
    // call readLastNotify() and decode battery/REC. Until then the
    // contract is honored with the cache + unknown battery.
    out.batteryPct = CamStatus::kBatteryUnknown;
    out.recording  = m_recording;
    out.model      = model();
    snprintf(out.camName, sizeof(out.camName), "%s", name());
    return true;
}

bool BleActionCamera::isLinkUp() const {
    return m_client != nullptr && m_client->isConnected();
}

int8_t BleActionCamera::linkRssi() {
    if (!isLinkUp()) {
        return 0;
    }
    const int rssi = m_client->getRssi();
    return static_cast<int8_t>(rssi < -127 ? -127 : (rssi > 0 ? 0 : rssi));
}

// ---------------------------------------------------------------------
// Notification intake (NimBLE host task -> fixed buffer)
// ---------------------------------------------------------------------
void BleActionCamera::handleNotify(const uint8_t* data, size_t len) {
    portENTER_CRITICAL(&m_notifyMux);
    m_notifyLen = (len > sizeof(m_notifyBuf)) ? sizeof(m_notifyBuf) : len;
    memcpy(m_notifyBuf, data, m_notifyLen);
    portEXIT_CRITICAL(&m_notifyMux);
}

size_t BleActionCamera::readLastNotify(uint8_t* out, size_t cap) {
    portENTER_CRITICAL(&m_notifyMux);
    const size_t n = (m_notifyLen > cap) ? cap : m_notifyLen;
    memcpy(out, m_notifyBuf, n);
    portEXIT_CRITICAL(&m_notifyMux);
    return n;
}
