// ===================================================================
//  UIManager.cpp — 1:1 visual clone of authentic pr3y/Bruce firmware
//  as captured on M5StickC Plus (240x135 landscape).
//
//  Source of truth:
//    display.cpp        drawMainBorder / drawStatusBar / drawSubmenu
//    MenuItemInterface  drawArrows / drawTitle
//    theme.h            DEFAULT_PRICOLOR 0xA80F
//    the uploaded screenshots
//
//  Accent rule: EVERYTHING is Bruce purple on TFT_BLACK. The only
//  exception is the blinking REC indicator (must stay red).
// ===================================================================
#include "UIManager.h"

#include <cstdio>
#include <cstring>

#include "AppConfig.h"
#include "Hal.h"

namespace {

// Authentic Bruce palette (RGB565). 0xA80F is DEFAULT_PRICOLOR;
// 0x880F is the default secondary used for unselected carousel items.
constexpr uint16_t kColBg      = 0x0000;
constexpr uint16_t kColAccent  = 0xA80F;
constexpr uint16_t kColDim     = 0x880F;
constexpr uint16_t kColRed     = 0xF800;

// Frame — copied from Bruce drawStatusBar() on a 240x135 panel:
//   drawRoundRect(5, 5, tftWidth-10, tftHeight-10, 5, priColor)
//   drawLine(5, 25, tftWidth-6, 25, priColor)
constexpr int16_t kPad        = 5;
constexpr int16_t kRadius     = 5;
constexpr int16_t kHeaderLine = 25;
constexpr int16_t kClockX     = 12;
constexpr int16_t kClockY     = 12;

// 48x48 PROGMEM icons, dead-centered in the body (y 26..134).
constexpr int16_t kIconSize = 48;
constexpr int16_t kIconX    = (240 - kIconSize) / 2;  // 96
constexpr int16_t kIconY    = 42;
constexpr int16_t kIconCy   = kIconY + kIconSize / 2; // 66
constexpr int16_t kLabelY   = 100;

constexpr int16_t kCharW6 = 6;
constexpr int16_t kCharH8 = 8;

// =====================================================================
// 48x48 1-bit PROGMEM bitmaps (MSB-first, 6 bytes/row). Regenerated
// from tools/gen_icons.py to match Bruce's WiFi / BLE / Config glyphs.
// Tinted kColAccent at blit time via drawBitmap(fg, bg).
// =====================================================================
static const uint8_t wifi_icon_bmp[288] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x3F, 0xFC, 0x00, 0x00,
    0x00, 0x01, 0xFF, 0xFF, 0x80, 0x00,
    0x00, 0x0F, 0xFF, 0xFF, 0xF0, 0x00,
    0x00, 0x3F, 0xFF, 0xFF, 0xFC, 0x00,
    0x00, 0x7F, 0xF0, 0x0F, 0xFE, 0x00,
    0x01, 0xFF, 0x00, 0x00, 0xFF, 0x80,
    0x03, 0xFC, 0x00, 0x00, 0x3F, 0xC0,
    0x07, 0xF0, 0x00, 0x00, 0x0F, 0xE0,
    0x0F, 0xC0, 0x00, 0x00, 0x03, 0xF0,
    0x1F, 0x80, 0x00, 0x00, 0x01, 0xF8,
    0x1F, 0x00, 0x00, 0x00, 0x00, 0xF8,
    0x0E, 0x00, 0x00, 0x00, 0x00, 0x70,
    0x00, 0x00, 0x0F, 0xF0, 0x00, 0x00,
    0x00, 0x00, 0x7F, 0xFE, 0x00, 0x00,
    0x00, 0x01, 0xFF, 0xFF, 0x80, 0x00,
    0x00, 0x03, 0xFF, 0xFF, 0xC0, 0x00,
    0x00, 0x07, 0xF8, 0x1F, 0xE0, 0x00,
    0x00, 0x0F, 0xC0, 0x03, 0xF0, 0x00,
    0x00, 0x07, 0x80, 0x01, 0xE0, 0x00,
    0x00, 0x03, 0x00, 0x00, 0xC0, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xC0, 0x00, 0x00,
    0x00, 0x00, 0x07, 0xE0, 0x00, 0x00,
    0x00, 0x00, 0x07, 0xE0, 0x00, 0x00,
    0x00, 0x00, 0x07, 0xE0, 0x00, 0x00,
    0x00, 0x00, 0x07, 0xE0, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xC0, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static const uint8_t ble_icon_bmp[288] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x01, 0x80, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xC0, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xE0, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xF0, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xFC, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xFE, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xDF, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xCF, 0x80, 0x00,
    0x00, 0x00, 0x03, 0xC7, 0xC0, 0x00,
    0x00, 0x00, 0x03, 0xC3, 0xF0, 0x00,
    0x00, 0x18, 0x03, 0xC0, 0xF8, 0x00,
    0x00, 0x3E, 0x03, 0xC0, 0x7C, 0x00,
    0x00, 0x3F, 0x83, 0xC1, 0xFC, 0x00,
    0x00, 0x1F, 0xE3, 0xC7, 0xF8, 0x00,
    0x00, 0x07, 0xFB, 0xDF, 0xE0, 0x00,
    0x00, 0x01, 0xFF, 0xFF, 0x80, 0x00,
    0x00, 0x00, 0x7F, 0xFE, 0x00, 0x00,
    0x00, 0x00, 0x1F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x1F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x7F, 0xFE, 0x00, 0x00,
    0x00, 0x01, 0xFF, 0xFF, 0x80, 0x00,
    0x00, 0x07, 0xFB, 0xDF, 0xE0, 0x00,
    0x00, 0x1F, 0xE3, 0xC7, 0xF8, 0x00,
    0x00, 0x3F, 0x83, 0xC1, 0xFC, 0x00,
    0x00, 0x3E, 0x03, 0xC0, 0x7C, 0x00,
    0x00, 0x18, 0x03, 0xC0, 0xF8, 0x00,
    0x00, 0x00, 0x03, 0xC3, 0xF0, 0x00,
    0x00, 0x00, 0x03, 0xC7, 0xC0, 0x00,
    0x00, 0x00, 0x03, 0xCF, 0x80, 0x00,
    0x00, 0x00, 0x03, 0xDF, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xFE, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xFC, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xF0, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xE0, 0x00, 0x00,
    0x00, 0x00, 0x03, 0xC0, 0x00, 0x00,
    0x00, 0x00, 0x01, 0x80, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static const uint8_t gear_icon_bmp[288] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x3F, 0xFC, 0x00, 0x00,
    0x00, 0x00, 0x1F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x1F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x1F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x1F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x0F, 0xF0, 0x00, 0x00,
    0x00, 0x80, 0x3F, 0xFC, 0x01, 0x00,
    0x01, 0xC0, 0xFF, 0xFF, 0x03, 0x80,
    0x03, 0xE1, 0xFF, 0xFF, 0x87, 0xC0,
    0x07, 0xF7, 0xFF, 0xFF, 0xEF, 0xE0,
    0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xE0,
    0x0F, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0,
    0x0F, 0xFF, 0xF8, 0x1F, 0xFF, 0xF0,
    0x1F, 0xFF, 0xE0, 0x07, 0xFF, 0xF8,
    0x1F, 0xFF, 0x80, 0x01, 0xFF, 0xF8,
    0x3F, 0xFF, 0x00, 0x00, 0xFF, 0xFC,
    0x1F, 0xFF, 0x00, 0x00, 0xFF, 0xF8,
    0x01, 0xFE, 0x00, 0x00, 0x7F, 0x80,
    0x00, 0xFE, 0x00, 0x00, 0x7F, 0x00,
    0x00, 0xFC, 0x00, 0x00, 0x3F, 0x00,
    0x00, 0xFC, 0x00, 0x00, 0x3F, 0x00,
    0x00, 0xFC, 0x00, 0x00, 0x3F, 0x00,
    0x00, 0xFC, 0x00, 0x00, 0x3F, 0x00,
    0x00, 0xFC, 0x00, 0x00, 0x3F, 0x00,
    0x00, 0xFC, 0x00, 0x00, 0x3F, 0x00,
    0x00, 0xFE, 0x00, 0x00, 0x7F, 0x00,
    0x01, 0xFE, 0x00, 0x00, 0x7F, 0x80,
    0x1F, 0xFF, 0x00, 0x00, 0xFF, 0xF8,
    0x3F, 0xFF, 0x00, 0x00, 0xFF, 0xFC,
    0x1F, 0xFF, 0x80, 0x01, 0xFF, 0xF8,
    0x1F, 0xFF, 0xE0, 0x07, 0xFF, 0xF8,
    0x0F, 0xFF, 0xF8, 0x1F, 0xFF, 0xF0,
    0x0F, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0,
    0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xE0,
    0x07, 0xF7, 0xFF, 0xFF, 0xEF, 0xE0,
    0x03, 0xE1, 0xFF, 0xFF, 0x87, 0xC0,
    0x01, 0xC0, 0xFF, 0xFF, 0x03, 0x80,
    0x00, 0x80, 0x3F, 0xFC, 0x01, 0x00,
    0x00, 0x00, 0x0F, 0xF0, 0x00, 0x00,
    0x00, 0x00, 0x1F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x1F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x1F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x1F, 0xF8, 0x00, 0x00,
    0x00, 0x00, 0x3F, 0xFC, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

// =====================================================================
// Header chrome — cloned from Bruce drawWifiSmall / drawWebUISmall /
// drawBatteryStatus, using pixel primitives so both display stacks
// (M5GFX and the Plus's vendored TFT_eSPI) can render them.
// =====================================================================
void thickLine(hal::Sprite& f, int16_t x0, int16_t y0, int16_t x1,
               int16_t y1, uint16_t color) {
    f.drawLine(x0, y0, x1, y1, color);
    f.drawLine(static_cast<int16_t>(x0 + 1), y0,
               static_cast<int16_t>(x1 + 1), y1, color);
    f.drawLine(x0, static_cast<int16_t>(y0 + 1), x1,
               static_cast<int16_t>(y1 + 1), color);
}

// Bruce drawArrows(): two 3-px wide lines forming a chevron.
void drawChevron(hal::Sprite& f, int16_t tipX, int16_t cy, int8_t dir,
                 uint16_t color) {
    const int16_t s = 10;
    const int16_t x2 = static_cast<int16_t>(tipX + dir * s);
    thickLine(f, tipX, cy, x2, static_cast<int16_t>(cy - s), color);
    thickLine(f, tipX, cy, x2, static_cast<int16_t>(cy + s), color);
}

void drawBatteryIcon(hal::Sprite& f, int16_t x, int16_t y, uint8_t pct,
                     uint16_t color) {
    // Bruce: 34x17 rounded body + 2 vertical dividers = 3 segments.
    f.drawRoundRect(x, y, 34, 17, 2, color);
    f.fillRect(static_cast<int16_t>(x + 34),
               static_cast<int16_t>(y + 5), 2, 7, color);  // nub
    const int16_t fillW =
        static_cast<int16_t>((30 * static_cast<int16_t>(pct)) / 100);
    if (fillW > 0) {
        f.fillRoundRect(static_cast<int16_t>(x + 2),
                        static_cast<int16_t>(y + 2), fillW, 13, 2, color);
    }
    f.drawLine(static_cast<int16_t>(x + 12), static_cast<int16_t>(y + 2),
               static_cast<int16_t>(x + 12), static_cast<int16_t>(y + 15),
               kColBg);
    f.drawLine(static_cast<int16_t>(x + 22), static_cast<int16_t>(y + 2),
               static_cast<int16_t>(x + 22), static_cast<int16_t>(y + 15),
               kColBg);
}

// =====================================================================
// Menu tables
// =====================================================================
enum class IconId : uint8_t { Radar, Rune, Gear };

struct PageItem {
    const char* name;
    IconId      icon;
};

constexpr PageItem kMainPages[] = {
    {"WiFi",   IconId::Radar},
    {"BLE",    IconId::Rune},
    {"Config", IconId::Gear},
};

const uint8_t* iconBitmap(IconId id) {
    switch (id) {
        case IconId::Radar: return wifi_icon_bmp;
        case IconId::Rune:  return ble_icon_bmp;
        case IconId::Gear:  return gear_icon_bmp;
    }
    return wifi_icon_bmp;
}

struct SubMenu {
    const char*        title;
    const char* const* names;
    uint8_t            total;
    uint8_t            camCount;  // names[0..camCount) map to cameras
};

constexpr const char* kWifiItems[] = {"GoPro", "SJCAM", "DJI", "Main Menu"};
constexpr const char* kBleItems[]  = {"GoPro", "Insta360", "Main Menu"};
constexpr const char* kCfgItems[]  = {"Controls", "About", "Main Menu"};

SubMenu subFor(UiView v) {
    switch (v) {
        case UiView::BleMenu:
            return {"Bluetooth", kBleItems, 3, 2};
        case UiView::ConfigMenu:
            return {"Config", kCfgItems, 3, 0};
        case UiView::WifiMenu:
        default:
            return {"WiFi", kWifiItems, 4, 3};
    }
}

CameraModel itemToModel(UiView menu, uint8_t idx) {
    if (menu == UiView::BleMenu) {
        return (idx == 0) ? CameraModel::GoPro : CameraModel::Insta360;
    }
    switch (idx) {
        case 0:  return CameraModel::GoProWiFi;
        case 1:  return CameraModel::SJCAM;
        default: return CameraModel::DJI;
    }
}

uint8_t pageCount(UiView v) {
    if (v == UiView::MainMenu) {
        return 3;
    }
    return subFor(v).total;
}

}  // namespace

// =====================================================================
// Lifecycle / input
// =====================================================================
bool UIManager::begin() {
    m_status.conn       = ConnState::Disconnected;
    m_status.batteryPct = CamStatus::kBatteryUnknown;
    m_status.camName[0] = '\0';

    auto& f = hal::frame();
    f.setColorDepth(hal::kSpriteColorDepth);
    return f.createSprite(cfg::ui::kWidth, cfg::ui::kHeight) != nullptr;
}

void UIManager::onStatus(const CamStatus& s) {
    if (s.conn == ConnState::Connecting &&
        m_lastConn != ConnState::Connecting) {
        m_animStartMs = m_lastFrameMs;
    }
    m_lastConn = s.conn;
    m_status   = s;
}

void UIManager::enterView(UiView v, uint32_t nowMs) {
    m_view        = v;
    m_sel         = 0;
    m_animStartMs = nowMs;
}

UiAction UIManager::onButtonA(ButtonStateMachine::Event e, uint32_t nowMs) {
    using Ev = ButtonStateMachine::Event;
    if (e == Ev::None) {
        return {};
    }

    if (m_view == UiView::Info) {
        enterView(UiView::ConfigMenu, nowMs);
        return {};
    }

    if (m_view == UiView::CameraControl) {
        if (e == Ev::Click) {
            return {UiActionType::Shutter, m_status.model};
        }
        if (e == Ev::LongPress) {
            const bool up = (m_status.conn == ConnState::Connected ||
                             m_status.conn == ConnState::Connecting);
            return {up ? UiActionType::Disconnect : UiActionType::Connect,
                    m_status.model};
        }
        return {};
    }

    if (e != Ev::Click) {
        return {};
    }

    if (m_view == UiView::MainMenu) {
        switch (m_sel) {
            case 0: enterView(UiView::WifiMenu, nowMs); break;
            case 1: enterView(UiView::BleMenu, nowMs); break;
            default: enterView(UiView::ConfigMenu, nowMs); break;
        }
        return {};
    }

    const SubMenu sm = subFor(m_view);

    if (m_sel >= sm.camCount) {
        // Trailing entries: Config's Controls/About, or "Main Menu".
        if (m_view == UiView::ConfigMenu && m_sel < sm.total - 1) {
            m_infoPage = m_sel;
            enterView(UiView::Info, nowMs);
            return {};
        }
        enterView(UiView::MainMenu, nowMs);
        return {};
    }

    const CameraModel target = itemToModel(m_view, m_sel);
    m_menuOrigin             = m_view;
    enterView(UiView::CameraControl, nowMs);

    m_status            = CamStatus{};
    m_status.conn       = ConnState::Disconnected;
    m_status.model      = target;
    m_status.batteryPct = CamStatus::kBatteryUnknown;
    snprintf(m_status.camName, sizeof(m_status.camName), "%s",
             toString(target));

    return {UiActionType::SelectCamera, target};
}

UiAction UIManager::onButtonB(ButtonStateMachine::Event e, uint32_t nowMs) {
    using Ev = ButtonStateMachine::Event;
    if (e == Ev::None) {
        return {};
    }

    if (m_view == UiView::Info) {
        enterView(UiView::ConfigMenu, nowMs);
        return {};
    }

    if (m_view == UiView::CameraControl) {
        switch (e) {
            case Ev::Click:
                return {UiActionType::SwitchMode, m_status.model};
            case Ev::DoubleClick:
                return {UiActionType::PowerOff, m_status.model};
            case Ev::LongPress: {
                const CameraModel m = m_status.model;
                enterView(m_menuOrigin, nowMs);
                return {UiActionType::LeaveCamera, m};
            }
            default:
                return {};
        }
    }

    if (e == Ev::Click) {
        m_sel = static_cast<uint8_t>((m_sel + 1) % pageCount(m_view));
    } else if (e == Ev::LongPress && m_view != UiView::MainMenu) {
        enterView(UiView::MainMenu, nowMs);
    }
    return {};
}

// =====================================================================
// Rendering
// =====================================================================
void UIManager::tick(uint32_t nowMs) {
    if (nowMs - m_lastFrameMs < cfg::ui::kFramePeriodMs) {
        return;
    }
    m_lastFrameMs = nowMs;
    render(nowMs);
}

void UIManager::render(uint32_t nowMs) {
    auto& f = hal::frame();
    f.fillSprite(kColBg);

    drawFrame();
    drawHeader();

    switch (m_view) {
        case UiView::MainMenu:
            drawPager();
            break;
        case UiView::WifiMenu:
        case UiView::BleMenu:
        case UiView::ConfigMenu:
            drawCarousel();
            break;
        case UiView::Info:
            drawInfo();
            break;
        case UiView::CameraControl:
            drawCameraControl(nowMs);
            break;
    }

    hal::push();
}

void UIManager::drawFrame() {
    auto& f = hal::frame();
    f.drawRoundRect(kPad, kPad, cfg::ui::kWidth - 2 * kPad,
                    cfg::ui::kHeight - 2 * kPad, kRadius, kColAccent);
    f.drawLine(kPad, kHeaderLine, cfg::ui::kWidth - kPad - 1, kHeaderLine,
               kColAccent);
}

void UIManager::drawHeader() {
    auto& f = hal::frame();
    f.setTextFont(1);
    f.setTextSize(1);
    f.setTextColor(kColAccent, kColBg);
    f.setTextDatum(TL_DATUM);

    const uint32_t s = m_lastFrameMs / 1000u;
    char buf[16];
    snprintf(buf, sizeof(buf), "%02u:%02u:%02u",
             static_cast<unsigned>((s / 3600u) % 24u),
             static_cast<unsigned>((s / 60u) % 60u),
             static_cast<unsigned>(s % 60u));
    f.drawString(buf, kClockX, kClockY);

    // Right: Cam:xx% then the M5 battery glyph. No SD / chrome icons.
    const uint8_t m5pct = hal::deviceBatteryPct();
    drawBatteryIcon(f, 198, 7, m5pct, kColAccent);

    f.setTextDatum(TR_DATUM);
    if (m_status.batteryPct == CamStatus::kBatteryUnknown) {
        snprintf(buf, sizeof(buf), "Cam:--%%");
    } else {
        snprintf(buf, sizeof(buf), "Cam:%u%%", m_status.batteryPct);
    }
    f.drawString(buf, 194, kClockY);
}

void UIManager::drawPager() {
    auto& f            = hal::frame();
    const PageItem& it = kMainPages[m_sel];

    f.drawBitmap(kIconX, kIconY, iconBitmap(it.icon), kIconSize, kIconSize,
                 kColAccent, kColBg);

    f.setTextFont(2);
    f.setTextSize(1);
    f.setTextColor(kColAccent, kColBg);
    f.setTextDatum(TC_DATUM);
    f.drawString(it.name, cfg::ui::kWidth / 2, kLabelY);

    // Chevrons sit on the far edges, vertically aligned with the icon.
    drawChevron(f, 16, kIconCy, +1, kColAccent);
    drawChevron(f, 223, kIconCy, -1, kColAccent);
}

void UIManager::drawCarousel() {
    auto& f          = hal::frame();
    const SubMenu sm = subFor(m_view);

    // Breadcrumb, top-left under the header line — Bruce drawSubmenu.
    f.setTextFont(1);
    f.setTextSize(1);
    f.setTextColor(kColAccent, kColBg);
    f.setTextDatum(TL_DATUM);
    f.drawString(sm.title, 12, 30);

    const char* prev = sm.names[(m_sel + sm.total - 1) % sm.total];
    const char* sel  = sm.names[m_sel];
    const char* next = sm.names[(m_sel + 1) % sm.total];

    // Previous: smaller / dimmer, above center.
    f.setTextFont(2);
    f.setTextSize(1);
    f.setTextColor(kColDim, kColBg);
    f.setTextDatum(TC_DATUM);
    f.drawString(prev, cfg::ui::kWidth / 2, 42);

    // Selected: larger Font4, bright, with a solid purple underline
    // whose width matches the text (Bruce drawFastHLine formula).
    f.setTextFont(4);
    f.setTextColor(kColAccent, kColBg);
    f.drawString(sel, cfg::ui::kWidth / 2, 64);
    const int16_t tw = static_cast<int16_t>(f.textWidth(sel));
    f.drawLine(static_cast<int16_t>((cfg::ui::kWidth - tw) / 2), 88,
               static_cast<int16_t>((cfg::ui::kWidth + tw) / 2), 88,
               kColAccent);

    // Next: smaller / dimmer, below the underline.
    f.setTextFont(2);
    f.setTextColor(kColDim, kColBg);
    f.drawString(next, cfg::ui::kWidth / 2, 100);
}

void UIManager::drawInfo() {
    auto& f = hal::frame();
    f.setTextFont(1);
    f.setTextSize(1);
    f.setTextColor(kColAccent, kColBg);
    f.setTextDatum(TL_DATUM);

    if (m_infoPage == 0) {
        int16_t y = 34;
        f.drawString("MENU:", 16, y);
        y += 12;
        f.drawString("  B=Next   Hold B=Back", 16, y);
        y += 11;
        f.drawString("  A=Enter", 16, y);
        y += 16;
        f.drawString("CAMERA:", 16, y);
        y += 12;
        f.drawString("  A=Shutter  Hold A=Link", 16, y);
        y += 11;
        f.drawString("  B=Mode     2xB=Cam Off", 16, y);
    } else {
        f.setTextDatum(MC_DATUM);
        f.setTextFont(2);
        f.drawString(cfg::kAppName, cfg::ui::kWidth / 2, 70);
        f.setTextFont(1);
        f.drawString("any key: back", cfg::ui::kWidth / 2, 96);
    }
}

void UIManager::drawCameraControl(uint32_t nowMs) {
    auto& f = hal::frame();

    if (m_status.conn == ConnState::Connecting) {
        drawConnecting(nowMs);
        return;
    }

    // Tiny breadcrumb = camera name, matching sub-menu chrome.
    f.setTextFont(1);
    f.setTextSize(1);
    f.setTextColor(kColAccent, kColBg);
    f.setTextDatum(TL_DATUM);
    f.drawString(m_status.camName, 12, 30);

    const int16_t cy = 80;

    if (m_status.conn == ConnState::Connected && m_status.recording) {
        const bool visible =
            ((nowMs / cfg::ui::kRecBlinkPeriodMs) % 2u) == 0u;
        if (visible) {
            f.fillCircle(cfg::ui::kWidth / 2 - 28, cy, 7, kColRed);
            f.setTextFont(2);
            f.setTextColor(kColRed, kColBg);
            f.setTextDatum(ML_DATUM);
            f.drawString("REC", cfg::ui::kWidth / 2 - 14, cy);
        }
        return;
    }

    if (m_status.conn == ConnState::ErrorTimeout) {
        // Clean FAILED: centered X, no underline, word dead-center.
        const int16_t cx = cfg::ui::kWidth / 2;
        thickLine(f, static_cast<int16_t>(cx - 12), 48,
                  static_cast<int16_t>(cx + 12), 72, kColAccent);
        thickLine(f, static_cast<int16_t>(cx + 12), 48,
                  static_cast<int16_t>(cx - 12), 72, kColAccent);
        f.setTextFont(4);
        f.setTextDatum(MC_DATUM);
        f.setTextColor(kColAccent, kColBg);
        f.drawString("FAILED", cx, 96);
        return;
    }

    f.setTextFont(4);
    f.setTextDatum(MC_DATUM);
    f.setTextColor(kColAccent, kColBg);
    const char* label =
        (m_status.conn == ConnState::Connected) ? "LINK OK" : "OFFLINE";
    f.drawString(label, cfg::ui::kWidth / 2, cy);
    const int16_t tw = static_cast<int16_t>(f.textWidth(label));
    f.drawLine(static_cast<int16_t>((cfg::ui::kWidth - tw) / 2),
               static_cast<int16_t>(cy + 16),
               static_cast<int16_t>((cfg::ui::kWidth + tw) / 2),
               static_cast<int16_t>(cy + 16), kColAccent);

    if (m_status.conn == ConnState::Disconnected) {
        f.setTextFont(1);
        f.setTextColor(kColDim, kColBg);
        f.setTextDatum(TC_DATUM);
        f.drawString("hold A to link", cfg::ui::kWidth / 2, 108);
    }
}

void UIManager::drawConnecting(uint32_t nowMs) {
    auto& f = hal::frame();

    // "CONNECTING" is locked at a fixed X. Dots grow to the right so
    // the word itself never jumps around the screen.
    const uint32_t phase = (nowMs / 400u) % 3u;
    char dots[4] = {};
    for (uint32_t i = 0; i < phase; ++i) {
        dots[i] = '.';
    }

    f.setTextFont(2);
    f.setTextSize(1);
    f.setTextColor(kColAccent, kColBg);
    f.setTextDatum(ML_DATUM);

    const int16_t wordW = static_cast<int16_t>(f.textWidth("CONNECTING"));
    const int16_t x =
        static_cast<int16_t>((cfg::ui::kWidth - wordW) / 2);
    const int16_t y = 80;
    f.drawString("CONNECTING", x, y);
    if (phase > 0) {
        f.drawString(dots, static_cast<int16_t>(x + wordW), y);
    }
}
