// ===================================================================
//  Insta360Cam.h — Insta360 (X3/X4/X5, RS) driver over BLE
//  (NimBLE central), speaking the reverse-engineered GPS Action
//  Remote protocol. GATT plumbing lives in BleActionCamera; this
//  class supplies the UUIDs and the exact command frames.
// ===================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

#include "cameras/BleActionCamera.h"

class Insta360Cam final : public BleActionCamera {
public:
    Insta360Cam();
    ~Insta360Cam() override = default;

    const char* name() const override { return "Insta360"; }
    CameraModel model() const override { return CameraModel::Insta360; }

    // GPS-Action-Remote verbs (BtnB double-click / long-hold).
    bool switchMode() override;
    bool powerOff() override;

protected:
    const uint8_t* recStartPayload(size_t& lenOut) const override;
    const uint8_t* recStopPayload(size_t& lenOut) const override;
};
