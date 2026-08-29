// ===================================================================
//  ActionCamera.h — abstract interface every camera driver implements.
//
//  Ownership: instances are created by CameraFactory as
//  std::unique_ptr<ActionCamera> and owned exclusively by the network
//  task (Core 0). All methods here execute ONLY in NetTask context —
//  they may block on I/O; the UI core never calls into them.
//
//  Phase 2 — two transports, one contract:
//    Transport::WifiAp : NetworkTask joins the AP (non-blocking poll),
//                        then calls the synchronous connect().
//    Transport::Ble    : NetworkTask drives the asynchronous trio
//                        beginConnect() / tickConnect() / abortConnect()
//                        so a 10 s BLE scan never blocks the task loop
//                        and BtnB can abort it instantly.
// ===================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

#include "AppTypes.h"

enum class Transport : uint8_t {
    WifiAp = 0,  // camera exposes a Wi-Fi AP + HTTP API (SJCAM, DJI)
    Ble          // camera is a BLE GATT server (GoPro, Insta360)
};

// Result of one tickConnect() pump of an asynchronous BLE connect.
enum class ConnectResult : uint8_t {
    Pending = 0,
    Success,
    Failed
};

class ActionCamera {
public:
    // Virtual destructor: mandatory, deletion happens through the
    // base-class pointer held by std::unique_ptr<ActionCamera>.
    virtual ~ActionCamera() = default;

    // Non-copyable, non-movable: drivers own sockets/GATT clients.
    ActionCamera(const ActionCamera&)            = delete;
    ActionCamera& operator=(const ActionCamera&) = delete;

    // ---- Transport selection ---------------------------------------
    virtual Transport transport() const { return Transport::WifiAp; }

    // ---- Wi-Fi path (synchronous) ----------------------------------

    // Protocol handshake. Invoked by the network task AFTER it has
    // joined the camera's AP — Wi-Fi link management is centralized in
    // NetworkTask.cpp, drivers only supply ssid()/password() metadata.
    // Returns false on failure (caller maps it to ErrorTimeout).
    // BLE drivers never receive this call.
    virtual bool connect() = 0;

    // ---- BLE path (asynchronous, non-blocking) ----------------------
    // Defaults are inert; only Transport::Ble drivers override them.

    // Kick off the async scan. Returns false if the BLE stack is down.
    virtual bool beginConnect() { return false; }

    // Pump the connect state machine. Called every NetTask loop tick.
    virtual ConnectResult tickConnect() { return ConnectResult::Failed; }

    // Cancel scan/connection-in-progress immediately (BtnB abort path).
    virtual void abortConnect() {}

    // ---- Common ------------------------------------------------------

    // Tear down the session. Must be idempotent.
    virtual void disconnect() = 0;

    virtual bool startRecording() = 0;
    virtual bool stopRecording()  = 0;

    // ---- Extended verbs (optional per protocol) ----------------------
    // Default no-op: drivers whose payloads haven't been captured yet
    // (SJCAM, DJI) silently ignore these; GoPro and Insta360 override.
    // Return value: true if the command was actually sent.
    virtual bool switchMode() { return false; }
    virtual bool powerOff()   { return false; }

    // Fill `out` with a fresh snapshot (battery, REC state, ...).
    // NetworkTask owns conn/rssi; the driver fills the payload fields.
    virtual bool pollStatus(CamStatus& out) = 0;

    // Link health, transport-specific. Wi-Fi drivers keep the default:
    // NetworkTask checks WiFi.status() itself for them.
    virtual bool isLinkUp() const { return true; }

    // Signal strength of the camera link in dBm (0 = not applicable).
    virtual int8_t linkRssi() { return 0; }

    // ---- Static driver metadata ------------------------------------
    virtual const char* name() const  = 0;
    virtual CameraModel model() const = 0;

    // Only meaningful for Transport::WifiAp drivers.
    virtual const char* ssid() const     { return ""; }
    virtual const char* password() const { return ""; }

    // ---- Shared behavior (template method, non-virtual) ------------

    // Toggle using the locally cached REC state. Drivers whose status
    // endpoint reports the true REC state should correct m_recording
    // inside pollStatus() so the cache can never drift.
    bool toggleRecord() {
        const bool ok = m_recording ? stopRecording() : startRecording();
        if (ok) {
            m_recording = !m_recording;
        }
        return ok;
    }

    bool isRecording() const { return m_recording; }

protected:
    ActionCamera() = default;

    bool m_recording = false;
};
