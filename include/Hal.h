// ===================================================================
//  Hal.h — hardware abstraction for M5StickC PLUS2 (primary) and
//  M5StickC Plus (legacy).
//
//  The two device libraries expose different rendering stacks:
//    PLUS2 : M5StickCPlus2 -> M5GFX/M5Unified, sprite = M5Canvas
//    Plus  : M5StickCPlus  -> vendored TFT_eSPI, sprite = TFT_eSprite
//  Their sprite APIs are call-compatible for everything this firmware
//  uses (createSprite / fillSprite / drawString / fillRect / fillCircle
//  / setTextDatum / pushSprite), so the UI code is written once against
//  the `hal::Sprite` alias and never touches a concrete type.
//
//  Header-only by design: every function is a thin inline shim.
// ===================================================================
#pragma once

#include "AppConfig.h"

#if defined(HW_M5STICKC_PLUS2)
    #include <M5StickCPlus2.h>
#elif defined(HW_M5STICKC_PLUS)
    #include <M5StickCPlus.h>
#else
    #error "Select a target: define HW_M5STICKC_PLUS2 or HW_M5STICKC_PLUS (see platformio.ini)"
#endif

namespace hal {

#if defined(HW_M5STICKC_PLUS2)
using Sprite = M5Canvas;
// PLUS2 has 2 MB PSRAM: a full-frame 16-bit canvas (240*135*2 = 64.8 KB)
// is allocated by M5GFX in PSRAM and costs no internal heap.
constexpr int kSpriteColorDepth = 16;
#else
using Sprite = TFT_eSprite;
// The Plus (PICO-D4) has no PSRAM. With Wi-Fi active, a contiguous
// 64.8 KB internal-heap block is not guaranteed, so we render at
// 8-bit color depth (32.4 KB). 565 color constants are quantized
// automatically by TFT_eSPI.
constexpr int kSpriteColorDepth = 8;
#endif

// -------------------------------------------------------------------
// CRASH POSTMORTEM (LoadProhibited @ EXCVADDR 0x18):
// The M5StickCPlus2 `StickCP2` wrapper stores its subsystems as
// REFERENCE members (a pointer table in RAM) into the real M5Unified
// `M5` global. On this firmware the BtnA slot read back null at
// runtime, so StickCP2.BtnA.isPressed() dereferenced nullptr+0x18
// (== offsetof(Button_Class::_press)). We therefore bypass the sugar
// wrapper completely and use the `M5` global directly — plain member
// access, no pointer slot that can ever be null. The wrapper library
// stays in lib_deps purely to pull in M5Unified/M5GFX.
// -------------------------------------------------------------------

// Full-frame sprite singleton. Created lazily, bound to the display.
// UIManager::begin() sets depth and allocates the pixel buffer.
inline Sprite& frame() {
#if defined(HW_M5STICKC_PLUS2)
    static M5Canvas s(&M5.Display);
#else
    static TFT_eSprite s(&M5.Lcd);
#endif
    return s;
}

// -------------------------------------------------------------------
// Device bring-up: power, display, buttons. Call once from setup().
// -------------------------------------------------------------------
inline void begin() {
#if defined(HW_M5STICKC_PLUS2)
    auto mcfg = M5.config();
    M5.begin(mcfg);  // M5Unified auto-detects the StickC PLUS2 board
    M5.Display.setRotation(cfg::ui::kRotationLandscape);
#else
    M5.begin();
    M5.Lcd.setRotation(cfg::ui::kRotationLandscape);
#endif
}

// Button/power housekeeping. Call once per UI frame, before sampling.
inline void update() {
    M5.update();
}

// -------------------------------------------------------------------
// Raw button levels. Deliberately minimal: ButtonStateMachine derives
// click / double-click / long-press itself, so the two libraries'
// diverging gesture APIs never leak into application code.
// -------------------------------------------------------------------
inline bool btnAPressed() {
    return M5.BtnA.isPressed();
}

inline bool btnBPressed() {
    return M5.BtnB.isPressed();
}

// Remote's own battery, 0..100 %. Feeds the Bruce top bar.
inline uint8_t deviceBatteryPct() {
#if defined(HW_M5STICKC_PLUS2)
    const int32_t lvl = M5.Power.getBatteryLevel();
    return static_cast<uint8_t>(lvl < 0 ? 0 : (lvl > 100 ? 100 : lvl));
#else
    // AXP192 exposes voltage only: map open-circuit 3.0–4.2 V to %.
    const float v   = M5.Axp.GetBatVoltage();
    const float pct = (v - 3.0f) * (100.0f / 1.2f);
    return static_cast<uint8_t>(pct < 0.0f ? 0.0f
                                           : (pct > 100.0f ? 100.0f : pct));
#endif
}

// Blast the finished frame to the panel in a single DMA-friendly write.
inline void push() {
    frame().pushSprite(0, 0);
}

}  // namespace hal
