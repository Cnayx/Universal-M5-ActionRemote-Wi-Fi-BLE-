// ===================================================================
//  AppTypes.h — POD types that cross the Core 1 (UI) <-> Core 0 (net)
//  boundary through FreeRTOS queues.
//
//  INVARIANT: everything in this file must remain trivially copyable.
//  Queues copy raw bytes; a non-POD member (std::string, vtable, ...)
//  here would be undefined behavior. Enforced by static_asserts below.
// ===================================================================
#pragma once

#include <cstdint>
#include <type_traits>

// -------------------------------------------------------------------
// Registered camera models (Factory registry order == BtnB cycle order)
// -------------------------------------------------------------------
enum class CameraModel : uint8_t {
    GoPro = 0,     // Open GoPro BLE (Hero 9+)
    Insta360,
    DJI,
    SJCAM,
    GoProWiFi,     // gpControl HTTP (Hero 4–8)
    Count  // sentinel — never instantiate
};

// -------------------------------------------------------------------
// Connection state machine (rendered on the UI)
// -------------------------------------------------------------------
enum class ConnState : uint8_t {
    Disconnected = 0,
    Connecting,
    Connected,
    ErrorTimeout
};

// -------------------------------------------------------------------
// Commands: UI (Core 1) -> Network task (Core 0)
// -------------------------------------------------------------------
enum class CamCmdType : uint8_t {
    Connect = 0,   // BtnA hold: connect to the active camera
    Disconnect,    // no gesture since Phase 2.2 (SwitchCamera/PowerOff
                   // cover it); kept for future bindings
    ToggleRecord,  // BtnA click: shutter start/stop
    SwitchCamera,  // BtnB click: activate `target`, drops connection
    SwitchMode,    // BtnB double-click: cycle the camera's mode
    PowerOff,      // BtnB long-hold: power the camera down
    PollStatus     // explicit refresh (NetTask also polls periodically)
};

struct CamCommand {
    CamCmdType  type;
    CameraModel target;  // only meaningful for SwitchCamera
};

// -------------------------------------------------------------------
// Status snapshot: Network task (Core 0) -> UI (Core 1).
// A complete, self-contained frame of truth — the UI never has to
// combine it with any other shared state.
// -------------------------------------------------------------------
struct CamStatus {
    ConnState   conn;
    CameraModel model;
    bool        recording;
    uint8_t     batteryPct;   // 0..100, kBatteryUnknown if not reported
    int8_t      rssi;         // dBm of the camera AP link, 0 if n/a
    char        camName[16];  // null-terminated display name

    static constexpr uint8_t kBatteryUnknown = 0xFF;
};

static_assert(std::is_trivially_copyable<CamCommand>::value,
              "CamCommand crosses a FreeRTOS queue and must stay POD");
static_assert(std::is_trivially_copyable<CamStatus>::value,
              "CamStatus crosses a FreeRTOS queue and must stay POD");
static_assert(sizeof(CamStatus) <= 24,
              "keep queue items small; queues copy by value");

// -------------------------------------------------------------------
// UI helpers (header-only, no allocation)
// -------------------------------------------------------------------
inline const char* toString(ConnState s) {
    switch (s) {
        case ConnState::Disconnected: return "DISCONNECTED";
        case ConnState::Connecting:   return "CONNECTING";
        case ConnState::Connected:    return "CONNECTED";
        case ConnState::ErrorTimeout: return "ERROR TIMEOUT";
    }
    return "?";
}

inline const char* toString(CameraModel m) {
    switch (m) {
        case CameraModel::GoPro:     return "GoPro";
        case CameraModel::Insta360:  return "Insta360";
        case CameraModel::DJI:       return "DJI";
        case CameraModel::SJCAM:     return "SJCAM";
        case CameraModel::GoProWiFi: return "GoPro";
        case CameraModel::Count:    break;
    }
    return "?";
}
