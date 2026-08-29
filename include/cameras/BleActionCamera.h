// ===================================================================
//  BleActionCamera.h — shared NimBLE central (client) base for all
//  BLE-transport cameras (currently Insta360; DJI pivoted back to
//  Wi-Fi in Phase 2.1).
//
//  Flow implemented once here, per the standard central pattern:
//    async scan for service UUID -> connect -> discover service +
//    characteristics -> subscribe to TX notifications.
//
//  Concurrency model:
//    - beginConnect()/tickConnect()/abortConnect() run in NetTask
//      (Core 0). The scan callbacks run on the NimBLE host task, so
//      the handoff (found flag + target address) goes through a
//      std::atomic phase with release/acquire ordering.
//    - TX notifications are copied into a fixed raw buffer under a
//      microsecond spinlock. This is BLE-plumbing internal to Core 0;
//      the UI hot path remains pure queue-based IPC, mutex-free.
//
//  Zero-String: UUIDs are const char*, payloads are raw byte arrays,
//  notifications land in fixed buffers. No heap churn per event.
//
//  Precondition: NimBLEDevice::init() has been performed by the radio
//  manager in NetworkTask.cpp before beginConnect() is called. This
//  class never initializes or deinitializes the BLE stack itself.
// ===================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

#include <atomic>

#include <NimBLEDevice.h>

#include <freertos/FreeRTOS.h>

#include "ActionCamera.h"

class BleActionCamera : public ActionCamera, private NimBLEScanCallbacks {
public:
    ~BleActionCamera() override;

    Transport transport() const override { return Transport::Ble; }

    // Synchronous connect is a Wi-Fi-path concept; never called for
    // BLE drivers (NetworkTask routes on transport()).
    bool connect() override { return false; }

    bool beginConnect() override;
    ConnectResult tickConnect() override;
    void abortConnect() override;

    void disconnect() override;

    bool startRecording() override;
    bool stopRecording() override;
    bool pollStatus(CamStatus& out) override;

    bool isLinkUp() const override;
    int8_t linkRssi() override;

protected:
    BleActionCamera(const char* serviceUuid, const char* writeCharUuid,
                    const char* notifyCharUuid);

    // Per-camera protocol payloads (raw bytes, defined in subclasses).
    virtual const uint8_t* recStartPayload(size_t& lenOut) const = 0;
    virtual const uint8_t* recStopPayload(size_t& lenOut) const  = 0;

    // Raw write to the camera's command (RX) characteristic.
    bool writeCommand(const uint8_t* data, size_t len);

    // Open GoPro CQ_COMMAND is a Write Request (with response).
    // Insta360 CE82 is Write Without Response. Default is the latter.
    virtual bool writeNeedsResponse() const { return false; }

    // Copies the most recent TX notification into `out` (up to `cap`
    // bytes) and returns the copied length; 0 if none received yet.
    // Subclasses use this in pollStatus() to parse telemetry.
    size_t readLastNotify(uint8_t* out, size_t cap);

private:
    enum class Phase : uint8_t {
        Idle = 0,   // no connect in progress
        Scanning,   // async scan running (NimBLE host task feeds us)
        Found,      // target seen; GATT connect pending in NetTask
        Failed      // scan ended without a match / link setup failed
    };

    // --- NimBLEScanCallbacks (NimBLE host task context) --------------
    void onResult(const NimBLEAdvertisedDevice* adv) override;
    void onScanEnd(const NimBLEScanResults& results, int reason) override;

    // --- NetTask context ---------------------------------------------
    bool establishLink();  // connect + discover + subscribe
    void teardownLink();   // stop scan, drop client, reset phase

    void handleNotify(const uint8_t* data, size_t len);

    const char* m_serviceUuid;
    const char* m_writeCharUuid;
    const char* m_notifyCharUuid;

    std::atomic<uint8_t> m_phase{static_cast<uint8_t>(Phase::Idle)};
    NimBLEAddress m_target{};

    NimBLEClient*               m_client    = nullptr;
    NimBLERemoteCharacteristic* m_writeChar = nullptr;

    portMUX_TYPE m_notifyMux = portMUX_INITIALIZER_UNLOCKED;
    uint8_t      m_notifyBuf[32] = {};
    size_t       m_notifyLen     = 0;
};
