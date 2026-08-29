// ===================================================================
//  GoProCam.h — GoPro driver over Open GoPro BLE (NimBLE central).
//
//  GATT plumbing lives in BleActionCamera; this class supplies the
//  Open GoPro Control & Query UUIDs, the official command frames,
//  and the post-connect handshake (claim camera control + keep-alive).
//
//  Transport is BLE, so NetworkTask's radio manager takes the BLE
//  path automatically — no Wi-Fi AP join, no HTTP.
// ===================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

#include "cameras/BleActionCamera.h"

class GoProCam final : public BleActionCamera {
public:
    GoProCam();
    ~GoProCam() override = default;

    const char* name() const override { return "GoPro"; }
    CameraModel model() const override { return CameraModel::GoPro; }

    // Open GoPro CQ_COMMAND is a GATT Write Request.
    bool writeNeedsResponse() const override { return true; }

    // Pairing + scan kickoff.
    bool beginConnect() override;
    // After GATT is up: claim external control.
    ConnectResult tickConnect() override;

    bool switchMode() override;
    bool powerOff() override;
    bool pollStatus(CamStatus& out) override;

protected:
    const uint8_t* recStartPayload(size_t& lenOut) const override;
    const uint8_t* recStopPayload(size_t& lenOut) const override;

private:
    bool claimControl();
    bool keepAlive();

    // 0 = Video preset group (1000), 1 = Photo preset group (1001).
    uint8_t m_presetGroup = 0;
};
