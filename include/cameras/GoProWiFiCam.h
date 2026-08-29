// ===================================================================
//  GoProWiFiCam.h — Hero 4–8 driver over the gpControl HTTP API.
//  BLE-capable cameras stay on GoProCam; this class is Wi-Fi only
//  (Transport::WifiAp). NetworkTask joins the camera AP, then calls
//  connect() on Core 0 — no delay(), no UI-core I/O.
// ===================================================================
#pragma once

#include "ActionCamera.h"

class GoProWiFiCam final : public ActionCamera {
public:
    GoProWiFiCam() = default;
    ~GoProWiFiCam() override = default;

    bool connect() override;
    void disconnect() override;
    bool startRecording() override;
    bool stopRecording() override;
    bool switchMode() override;
    bool powerOff() override;
    bool pollStatus(CamStatus& out) override;

    const char* name() const override { return "GoPro"; }
    const char* ssid() const override;
    const char* password() const override;
    CameraModel model() const override { return CameraModel::GoProWiFi; }

private:
    bool sendSimpleCommand(const char* path);

    // 0 = Video (mode?p=0), 1 = Photo (mode?p=1).
    uint8_t m_mode = 0;
};
