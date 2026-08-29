#include "cameras/GoProCam.h"

#include <NimBLEDevice.h>

#include "AppConfig.h"

namespace {

// -------------------------------------------------------------------
// Open GoPro 2.0 command frames (CQ_COMMAND, b5f90072).
// First byte is the remaining length of the packet.
// Spec: https://gopro.github.io/OpenGoPro/ble
// -------------------------------------------------------------------

// Set Shutter (cmd 0x01): 1-byte toggle, 1 = start, 0 = stop.
constexpr uint8_t kShutterStart[] = {0x03, 0x01, 0x01, 0x01};
constexpr uint8_t kShutterStop[]  = {0x03, 0x01, 0x01, 0x00};

// Sleep (cmd 0x05): camera powers down; BLE link drops shortly after.
constexpr uint8_t kSleep[] = {0x01, 0x05};

// Load Preset Group (cmd 0x3E): 16-bit group ID, big-endian.
//   1000 (0x03E8) = Video, 1001 (0x03E9) = Photo.
constexpr uint8_t kPresetVideo[] = {0x04, 0x3E, 0x02, 0x03, 0xE8};
constexpr uint8_t kPresetPhoto[] = {0x04, 0x3E, 0x02, 0x03, 0xE9};

// Set Camera Control Status (cmd 0x69): 1 = EXTERNAL (this remote).
// Hero 11+ rejects shutter/preset writes until control is claimed.
constexpr uint8_t kClaimControl[] = {0x03, 0x69, 0x01, 0x01};

// Keep-Alive (cmd 0x5B): value 0x42. Required ~every 3 s or the
// camera drops the BLE session. NetTask's 2 s poll cadence carries it.
constexpr uint8_t kKeepAlive[] = {0x03, 0x5B, 0x01, 0x42};

}  // namespace

GoProCam::GoProCam()
    : BleActionCamera(cfg::ble::gopro::kServiceUuid,
                      cfg::ble::gopro::kWriteCharUuid,
                      cfg::ble::gopro::kNotifyCharUuid) {}

bool GoProCam::beginConnect() {
    // Headless remote: Just-Works bonding, no PIN/MITM. The camera
    // still has to be in pairing mode the first time (hold Bluetooth
    // button / Connections menu). Subsequent connects reuse the bond.
    if (NimBLEDevice::isInitialized()) {
        NimBLEDevice::setSecurityAuth(/*bond=*/true, /*mitm=*/false,
                                      /*sc=*/true);
        NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
    }
    return BleActionCamera::beginConnect();
}

ConnectResult GoProCam::tickConnect() {
    const ConnectResult r = BleActionCamera::tickConnect();
    if (r == ConnectResult::Success) {
        // Handshake: claim EXTERNAL control so shutter/preset writes
        // are accepted. Failure here still leaves the GATT link up —
        // older Hero 9/10 cameras ignore 0x69 and work anyway.
        claimControl();
        keepAlive();
    }
    return r;
}

const uint8_t* GoProCam::recStartPayload(size_t& lenOut) const {
    lenOut = sizeof(kShutterStart);
    return kShutterStart;
}

const uint8_t* GoProCam::recStopPayload(size_t& lenOut) const {
    lenOut = sizeof(kShutterStop);
    return kShutterStop;
}

bool GoProCam::switchMode() {
    // Cycle Video <-> Photo via Load Preset Group.
    m_presetGroup = static_cast<uint8_t>(1u - m_presetGroup);
    if (m_presetGroup == 0) {
        return writeCommand(kPresetVideo, sizeof(kPresetVideo));
    }
    return writeCommand(kPresetPhoto, sizeof(kPresetPhoto));
}

bool GoProCam::powerOff() {
    return writeCommand(kSleep, sizeof(kSleep));
}

bool GoProCam::pollStatus(CamStatus& out) {
    keepAlive();
    return BleActionCamera::pollStatus(out);
}

bool GoProCam::claimControl() {
    return writeCommand(kClaimControl, sizeof(kClaimControl));
}

bool GoProCam::keepAlive() {
    return writeCommand(kKeepAlive, sizeof(kKeepAlive));
}
