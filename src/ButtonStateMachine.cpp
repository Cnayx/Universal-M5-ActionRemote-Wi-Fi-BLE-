#include "ButtonStateMachine.h"

#include "AppConfig.h"

ButtonStateMachine::Event ButtonStateMachine::update(bool pressed,
                                                     uint32_t nowMs) {
    switch (m_state) {
        case State::Idle:
            if (pressed) {
                m_state   = State::FirstPress;
                m_pressMs = nowMs;
            }
            break;

        case State::FirstPress:
            if (!pressed) {
                m_state     = State::WaitSecond;
                m_releaseMs = nowMs;
            } else if (nowMs - m_pressMs >= cfg::btn::kLongPressMs) {
                m_state = State::LongReported;
                return Event::LongPress;
            }
            break;

        case State::WaitSecond:
            if (pressed) {
                m_state   = State::SecondPress;
                m_pressMs = nowMs;
            } else if (nowMs - m_releaseMs >= cfg::btn::kDoubleClickMs) {
                m_state = State::Idle;
                return Event::Click;
            }
            break;

        case State::SecondPress:
            if (!pressed) {
                m_state = State::Idle;
                return Event::DoubleClick;
            }
            break;

        case State::LongReported:
            if (!pressed) {
                m_state = State::Idle;
            }
            break;
    }
    return Event::None;
}
