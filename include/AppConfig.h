// ===================================================================
//  AppConfig.h — single tuning point for the entire firmware.
//  Compile-time constants only: no code, no allocations, no magic
//  numbers anywhere else in the codebase.
// ===================================================================
#pragma once

#include <cstdint>

namespace cfg {

// -------------------------------------------------------------------
// Firmware identity
// -------------------------------------------------------------------
constexpr char kAppName[] = "ActionCam Remote";

// -------------------------------------------------------------------
// FreeRTOS topology
//   Core 0 : network task (Wi-Fi, HTTP, ArduinoJson)
//   Core 1 : Arduino loopTask (UI rendering + button state machines)
// -------------------------------------------------------------------
namespace task {
constexpr int      kNetCore       = 0;
constexpr uint32_t kNetStackBytes = 12288;  // HTTPClient + JSON headroom
constexpr uint32_t kNetPriority   = 2;      // above idle, below Wi-Fi stack
constexpr char     kNetName[]     = "NetTask";
}  // namespace task

// -------------------------------------------------------------------
// IPC — the ONLY communication channel between cores.
// POD structs through queues; no shared state, no hot-path mutexes.
// -------------------------------------------------------------------
namespace ipc {
constexpr uint8_t  kCmdQueueLen         = 8;   // UI -> NetTask commands
constexpr uint8_t  kStatusQueueLen      = 4;   // NetTask -> UI snapshots
constexpr uint32_t kCmdEnqueueTimeoutMs = 10;  // UI must never block longer
}  // namespace ipc

// -------------------------------------------------------------------
// Networking
// -------------------------------------------------------------------
namespace net {
constexpr uint32_t kWifiConnectTimeoutMs = 15000;  // -> ERROR_TIMEOUT state
constexpr uint32_t kHttpTimeoutMs        = 4000;   // per-request budget
constexpr uint32_t kStatusPollPeriodMs   = 2000;   // battery / REC refresh
constexpr uint8_t  kHttpRetryCount       = 2;
}  // namespace net

// -------------------------------------------------------------------
// UI (landscape 240x135, full-frame sprite, single pushSprite per frame)
// -------------------------------------------------------------------
namespace ui {
constexpr int16_t  kWidth             = 240;
constexpr int16_t  kHeight            = 135;
constexpr uint8_t  kRotationLandscape = 3;    // USB port on the right
constexpr uint32_t kFramePeriodMs     = 33;   // ~30 FPS cap
constexpr uint32_t kRecBlinkPeriodMs  = 500;  // REC dot blink half-period

// "Hacker terminal" typewriter animation (CONNECTING view):
constexpr uint32_t kTypeCharMs     = 45;    // per-character delay
constexpr uint32_t kTypeEndHoldMs  = 1200;  // pause before clear/loop
constexpr uint32_t kCursorBlinkMs  = 400;   // block-cursor half-period
}  // namespace ui

// -------------------------------------------------------------------
// Buttons (M5.BtnA = front shutter, M5.BtnB = side mode-cycle)
// -------------------------------------------------------------------
namespace btn {
// 1000 ms guard: the BtnB hold now triggers PowerOff, which deserves
// a deliberate press (also applies to BtnA hold-to-connect).
constexpr uint32_t kLongPressMs   = 1000;
constexpr uint32_t kDoubleClickMs = 350;  // max gap between clicks
}  // namespace btn

// -------------------------------------------------------------------
// BLE (GoPro Open GoPro + Insta360 GPS Remote). Radio coexistence
// rule: Wi-Fi and BLE are never up simultaneously — see the radio
// manager in NetworkTask.cpp.
// -------------------------------------------------------------------
namespace ble {
constexpr uint32_t kScanTimeoutMs    = 10000;  // async, abortable
constexpr uint32_t kConnectTimeoutMs = 5000;   // per GATT connect attempt
// Whole-flow ceiling (scan + connect + discovery), enforced by NetTask:
constexpr uint32_t kOverallConnectTimeoutMs = 18000;

// Open GoPro Control & Query service (Hero 9+ / Open GoPro 2.0).
// Commands are written to CQ_COMMAND; CQ_COMMAND_RESP notifies ACKs.
namespace gopro {
constexpr char kServiceUuid[]    = "0000fea6-0000-1000-8000-00805f9b34fb";
constexpr char kWriteCharUuid[]  = "b5f90072-aa8d-11e3-9046-0002a5d5c51b";
constexpr char kNotifyCharUuid[] = "b5f90073-aa8d-11e3-9046-0002a5d5c51b";
}  // namespace gopro

// Insta360 GPS Action Remote GATT (reverse-engineered, verified):
// commands are written raw to CE82; CE81 carries notifications.
namespace insta360 {
constexpr char kServiceUuid[]    = "0000ce80-0000-1000-8000-00805f9b34fb";
constexpr char kWriteCharUuid[]  = "0000ce82-0000-1000-8000-00805f9b34fb";
constexpr char kNotifyCharUuid[] = "0000ce81-0000-1000-8000-00805f9b34fb";
}  // namespace insta360
}  // namespace ble

// -------------------------------------------------------------------
// Per-camera Wi-Fi credentials (SJCAM / DJI — BLE cameras don't use
// these). TODO(user): replace placeholders with real AP credentials.
// -------------------------------------------------------------------
namespace cams {

struct WifiCred {
    const char* ssid;
    const char* pass;
};

constexpr WifiCred kGoPro    = {"GOPRO_WIFI_NAME",    "GOPRO_WIFI_PASS"};
constexpr WifiCred kInsta360 = {"INSTA360_WIFI_NAME", "INSTA360_WIFI_PASS"};
constexpr WifiCred kDJI      = {"DJI_WIFI_NAME",      "DJI_WIFI_PASS"};
constexpr WifiCred kSJCAM    = {"SJCAM_WIFI_NAME",    "SJCAM_WIFI_PASS"};

}  // namespace cams

}  // namespace cfg
