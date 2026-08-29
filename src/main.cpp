// ===================================================================
//  main.cpp — boot + the Core 1 UI loop (Bruce frontend).
//
//  Core split (see AppConfig.h):
//    Core 0 : NetworkTask — Wi-Fi/BLE, HTTP, GATT (may block freely)
//    Core 1 : this loop   — gestures + menu system (never blocks)
//
//  Input pipeline per frame:
//    hal buttons -> ButtonStateMachine (gesture FSM, context-free)
//                -> UIManager (view state machine, context-aware)
//                -> UiAction -> IPC command queue -> Core 0
//
//  main.cpp knows nothing about views; UIManager knows nothing about
//  queues. The UiAction enum is the entire coupling surface.
// ===================================================================
#include <Arduino.h>

#include "AppConfig.h"
#include "AppTypes.h"
#include "ButtonStateMachine.h"
#include "Hal.h"
#include "NetworkTask.h"
#include "UIManager.h"

namespace {

UIManager          s_ui;
ButtonStateMachine s_btnA;
ButtonStateMachine s_btnB;

// Confirmed by every CamStatus snapshot; UiAction carries the target
// for SelectCamera, everything else applies to the active model.
CameraModel s_activeModel = CameraModel::GoPro;

[[noreturn]] void fatalHalt(const char* msg) {
    log_e("FATAL: %s", msg);
    for (;;) {
        vTaskDelay(portMAX_DELAY);
    }
}

void applyAction(const UiAction& a) {
    switch (a.type) {
        case UiActionType::None:
            break;

        case UiActionType::SelectCamera:
            // The ONLY place SwitchCamera enters the IPC queue: the
            // user explicitly picked a camera from a sub-menu.
            s_activeModel = a.target;
            net::sendCommand({CamCmdType::SwitchCamera, s_activeModel});
            break;

        case UiActionType::Shutter:
            net::sendCommand({CamCmdType::ToggleRecord, s_activeModel});
            break;

        case UiActionType::Connect:
            net::sendCommand({CamCmdType::Connect, s_activeModel});
            break;

        case UiActionType::Disconnect:
        case UiActionType::LeaveCamera:
            // Exiting the control view also drops the link — a camera
            // nobody is controlling shouldn't drain either battery.
            net::sendCommand({CamCmdType::Disconnect, s_activeModel});
            break;

        case UiActionType::SwitchMode:
            net::sendCommand({CamCmdType::SwitchMode, s_activeModel});
            break;

        case UiActionType::PowerOff:
            net::sendCommand({CamCmdType::PowerOff, s_activeModel});
            break;
    }
}

}  // namespace

void setup() {
    hal::begin();

    if (!s_ui.begin()) {
        fatalHalt("frame sprite allocation failed");
    }
    if (!net::start()) {
        fatalHalt("network task/queue creation failed");
    }
}

void loop() {
    const uint32_t now = millis();
    hal::update();

    // Gestures -> view state machine -> IPC.
    applyAction(s_ui.onButtonA(s_btnA.update(hal::btnAPressed(), now), now));
    applyAction(s_ui.onButtonB(s_btnB.update(hal::btnBPressed(), now), now));

    // Status intake + render (self-paced, single pushSprite inside).
    CamStatus st;
    if (net::receiveStatus(st)) {
        s_ui.onStatus(st);
    }
    s_ui.tick(now);

    // Cooperative single-tick yield: feeds the idle task/WDT and lets
    // Wi-Fi housekeeping run. Not a blocking delay — worst-case added
    // input latency is 1 ms.
    vTaskDelay(1);
}
