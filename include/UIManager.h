// ===================================================================
//  UIManager.h — authentic pr3y/Bruce visual clone for Core 1.
//
//  Pixel layout taken from the official firmware (display.cpp,
//  MenuItemInterface.h) and the StickC Plus screenshots:
//    - 1-px magenta rounded-rect frame inset 5 px, radius 5
//    - header separator at Y=25
//    - main menu: one 48x48 PROGMEM icon, label, edge chevrons
//    - sub-menu: dim prev / large underlined selected / dim next
//
//  UIManager is a pure view state machine. It never touches queues.
// ===================================================================
#pragma once

#include <cstddef>
#include <cstdint>

#include "AppTypes.h"
#include "ButtonStateMachine.h"

enum class UiView : uint8_t {
    MainMenu = 0,
    WifiMenu,
    BleMenu,
    ConfigMenu,
    Info,            // Controls / About detail (any key -> Config)
    CameraControl
};

enum class UiActionType : uint8_t {
    None = 0,
    SelectCamera,
    Shutter,
    Connect,
    Disconnect,
    SwitchMode,
    PowerOff,
    LeaveCamera
};

struct UiAction {
    UiActionType type   = UiActionType::None;
    CameraModel  target = CameraModel::GoPro;
};

class UIManager {
public:
    bool begin();
    void onStatus(const CamStatus& s);
    UiAction onButtonA(ButtonStateMachine::Event e, uint32_t nowMs);
    UiAction onButtonB(ButtonStateMachine::Event e, uint32_t nowMs);
    void tick(uint32_t nowMs);

private:
    void enterView(UiView v, uint32_t nowMs);

    void render(uint32_t nowMs);
    void drawFrame();
    void drawHeader();
    void drawPager();
    void drawCarousel();
    void drawInfo();
    void drawCameraControl(uint32_t nowMs);
    void drawConnecting(uint32_t nowMs);

    UiView  m_view       = UiView::MainMenu;
    UiView  m_menuOrigin = UiView::WifiMenu;
    uint8_t m_sel        = 0;
    uint8_t m_infoPage   = 0;  // 0 = Controls, 1 = About

    CamStatus m_status{};
    ConnState m_lastConn = ConnState::Disconnected;

    uint32_t m_lastFrameMs = 0;
    uint32_t m_animStartMs = 0;
};
