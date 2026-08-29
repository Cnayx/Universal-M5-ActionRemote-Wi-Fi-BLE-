// ===================================================================
//  ButtonStateMachine.h — gesture detection from a raw pressed level.
//
//  One instance per physical button. Fed once per UI frame with the
//  debounced level from hal::btnXPressed() and the current millis().
//  Purely time-driven, zero blocking, no interrupts, no heap.
//
//  Emitted gestures:
//    Click       — press+release, no second press within the window
//    DoubleClick — two clicks within cfg::btn::kDoubleClickMs
//    LongPress   — held for cfg::btn::kLongPressMs (fires while held)
//
//  Note: Click is intentionally reported only after the double-click
//  window expires, so a DoubleClick never also produces a Click.
// ===================================================================
#pragma once

#include <cstdint>

class ButtonStateMachine {
public:
    enum class Event : uint8_t {
        None = 0,
        Click,
        DoubleClick,
        LongPress
    };

    // Sample the button. Returns at most one event per call.
    // `pressed` is the raw level (already debounced by the M5 library
    // and by the ~33 ms frame-rate sampling cadence).
    Event update(bool pressed, uint32_t nowMs);

private:
    enum class State : uint8_t {
        Idle,          // released, nothing pending
        FirstPress,    // held; candidate for click or long-press
        WaitSecond,    // released; double-click window running
        SecondPress,   // second press inside the window
        LongReported   // long-press already emitted; waiting release
    };

    State    m_state     = State::Idle;
    uint32_t m_pressMs   = 0;
    uint32_t m_releaseMs = 0;
};
