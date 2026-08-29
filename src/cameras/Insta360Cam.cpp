#include "cameras/Insta360Cam.h"

#include "AppConfig.h"

namespace {

// -------------------------------------------------------------------
// Reverse-engineered Insta360 GPS Action Remote frames, written raw
// to characteristic CE82 (no response). Frame layout:
//   FC EF FE 86 | 00 03 | 01 | <action> | <param>
//   magic         length  cmd   action     parameter
// -------------------------------------------------------------------
constexpr uint8_t kShutterToggle[] = {0xFC, 0xEF, 0xFE, 0x86,
                                      0x00, 0x03, 0x01, 0x02, 0x00};
constexpr uint8_t kModeSwitch[]    = {0xFC, 0xEF, 0xFE, 0x86,
                                      0x00, 0x03, 0x01, 0x01, 0x00};
constexpr uint8_t kPowerOff[]      = {0xFC, 0xEF, 0xFE, 0x86,
                                      0x00, 0x03, 0x01, 0x00, 0x03};

}  // namespace

Insta360Cam::Insta360Cam()
    : BleActionCamera(cfg::ble::insta360::kServiceUuid,
                      cfg::ble::insta360::kWriteCharUuid,
                      cfg::ble::insta360::kNotifyCharUuid) {}

// The remote protocol exposes a single shutter TOGGLE, not discrete
// start/stop verbs. Both contract methods emit the same frame; the
// base class's m_recording cache tracks which half of the toggle we
// are on (commands are acknowledged, keeping the cache honest).
const uint8_t* Insta360Cam::recStartPayload(size_t& lenOut) const {
    lenOut = sizeof(kShutterToggle);
    return kShutterToggle;
}

const uint8_t* Insta360Cam::recStopPayload(size_t& lenOut) const {
    lenOut = sizeof(kShutterToggle);
    return kShutterToggle;
}

bool Insta360Cam::switchMode() {
    return writeCommand(kModeSwitch, sizeof(kModeSwitch));
}

bool Insta360Cam::powerOff() {
    return writeCommand(kPowerOff, sizeof(kPowerOff));
}
