#include "leak_engine.h"

#include <cmath>

namespace stillat {

LeakEngine::LeakEngine(const ProtectionConfig& cfg) : cfg_(cfg) {}

void LeakEngine::beginDriveOpen() {
    drive_ = ValveDrive::DRIVE_OPEN;
    valve_state_ = ValveState::OPENING;
    valve_drive_sec_ = 0;
}

void LeakEngine::beginDriveClose() {
    drive_ = ValveDrive::DRIVE_CLOSE;
    valve_state_ = ValveState::CLOSING;
    valve_drive_sec_ = 0;
}

void LeakEngine::requestOpen() {
    if (test_state_ == MicroLeakTestState::CLOSING_FOR_TEST ||
        test_state_ == MicroLeakTestState::SETTLING ||
        test_state_ == MicroLeakTestState::MEASURING) {
        test_state_ = MicroLeakTestState::IDLE;
    }
    if (valve_state_ != ValveState::OPEN) {
        beginDriveOpen();
    }
}

void LeakEngine::requestClose() {
    if (test_state_ == MicroLeakTestState::CLOSING_FOR_TEST ||
        test_state_ == MicroLeakTestState::SETTLING ||
        test_state_ == MicroLeakTestState::MEASURING ||
        test_state_ == MicroLeakTestState::REOPENING) {
        test_state_ = MicroLeakTestState::IDLE;
    }
    if (valve_state_ != ValveState::CLOSED) {
        beginDriveClose();
    }
}

bool LeakEngine::startMicroLeakTest() {
    if (valve_state_ != ValveState::OPEN) {
        return false;
    }
    if (test_state_ == MicroLeakTestState::CLOSING_FOR_TEST ||
        test_state_ == MicroLeakTestState::SETTLING ||
        test_state_ == MicroLeakTestState::MEASURING ||
        test_state_ == MicroLeakTestState::REOPENING) {
        return false;
    }
    test_state_ = MicroLeakTestState::CLOSING_FOR_TEST;
    test_timer_sec_ = 0;
    test_start_pressure_bar_ = 0.0f;
    beginDriveClose();
    return true;
}

void LeakEngine::abortMicroLeakTest() {
    if (test_state_ == MicroLeakTestState::CLOSING_FOR_TEST ||
        test_state_ == MicroLeakTestState::SETTLING ||
        test_state_ == MicroLeakTestState::MEASURING) {
        test_state_ = MicroLeakTestState::IDLE;
        beginDriveOpen();
    }
}

void LeakEngine::clearAlert() {
    alert_ = LeakAlert::NONE;
    burst_sec_ = 0;
    continuous_flow_sec_ = 0;
    floor_wet_sec_ = 0;
}

ValveDrive LeakEngine::tick(uint32_t dt_sec, const WaterInputs& in) {
    if (dt_sec == 0) {
        return drive_;
    }

    updateValveActuator(dt_sec, in);
    updateMicroLeakTest(dt_sec, in);
    evaluateProtections(dt_sec, in);

    return drive_;
}

void LeakEngine::updateValveActuator(uint32_t dt_sec, const WaterInputs& in) {
    if (drive_ == ValveDrive::DRIVE_OPEN) {
        if (in.open_limit_hit) {
            drive_ = ValveDrive::IDLE;
            valve_state_ = ValveState::OPEN;
            valve_drive_sec_ = 0;
            return;
        }
        valve_drive_sec_ += dt_sec;
        if (valve_drive_sec_ >= cfg_.valve_timeout_sec) {
            drive_ = ValveDrive::IDLE;
            valve_state_ = ValveState::FAULT;
            alert_ = LeakAlert::VALVE_FAULT;
        }
    } else if (drive_ == ValveDrive::DRIVE_CLOSE) {
        if (in.closed_limit_hit) {
            drive_ = ValveDrive::IDLE;
            valve_state_ = ValveState::CLOSED;
            valve_drive_sec_ = 0;
            return;
        }
        valve_drive_sec_ += dt_sec;
        if (valve_drive_sec_ >= cfg_.valve_timeout_sec) {
            drive_ = ValveDrive::IDLE;
            valve_state_ = ValveState::FAULT;
            alert_ = LeakAlert::VALVE_FAULT;
        }
    }
}

void LeakEngine::updateMicroLeakTest(uint32_t dt_sec, const WaterInputs& in) {
    switch (test_state_) {
        case MicroLeakTestState::CLOSING_FOR_TEST:
            if (valve_state_ == ValveState::FAULT) {
                test_state_ = MicroLeakTestState::IDLE;
            } else if (valve_state_ == ValveState::CLOSED) {
                test_state_ = MicroLeakTestState::SETTLING;
                test_timer_sec_ = 0;
            }
            break;

        case MicroLeakTestState::SETTLING:
            test_timer_sec_ += dt_sec;
            if (test_timer_sec_ >= cfg_.micro_leak_settle_sec) {
                if (!in.pressure_valid) {
                    test_state_ = MicroLeakTestState::REOPENING;
                    beginDriveOpen();
                    return;
                }
                test_start_pressure_bar_ = in.pressure_bar;
                test_timer_sec_ = 0;
                test_state_ = MicroLeakTestState::MEASURING;
            }
            break;

        case MicroLeakTestState::MEASURING:
            if (!in.pressure_valid) {
                test_state_ = MicroLeakTestState::REOPENING;
                beginDriveOpen();
                return;
            }
            test_timer_sec_ += dt_sec;
            if (test_timer_sec_ >= cfg_.micro_leak_measure_sec) {
                float drop = test_start_pressure_bar_ - in.pressure_bar;
                if (drop < 0.0f) {
                    drop = 0.0f;
                }
                last_test_drop_bar_ = drop;
                if (drop >= cfg_.micro_leak_drop_bar) {
                    alert_ = LeakAlert::MICRO_LEAK;
                    if (cfg_.auto_shutoff && cfg_.auto_shutoff_on_micro_leak) {
                        test_state_ = MicroLeakTestState::LAST_FAIL;
                        return;
                    }
                    test_state_ = MicroLeakTestState::REOPENING;
                    beginDriveOpen();
                } else {
                    test_state_ = MicroLeakTestState::REOPENING;
                    beginDriveOpen();
                }
            }
            break;

        case MicroLeakTestState::REOPENING:
            if (valve_state_ == ValveState::OPEN) {
                test_state_ = (alert_ == LeakAlert::MICRO_LEAK)
                                  ? MicroLeakTestState::LAST_FAIL
                                  : MicroLeakTestState::LAST_PASS;
            } else if (valve_state_ == ValveState::FAULT) {
                test_state_ = MicroLeakTestState::IDLE;
            }
            break;

        default:
            break;
    }
}

void LeakEngine::evaluateProtections(uint32_t dt_sec, const WaterInputs& in) {
    // 1. Floor leak probe (always active, even if flow sensor is idle)
    if (in.floor_leak_wet) {
        floor_wet_sec_ += dt_sec;
        if (floor_wet_sec_ >= cfg_.floor_debounce_sec) {
            if (valve_state_ != ValveState::FAULT) {
                alert_ = LeakAlert::FLOOR_SENSOR;
                if (cfg_.auto_shutoff && valve_state_ != ValveState::CLOSED &&
                    drive_ != ValveDrive::DRIVE_CLOSE) {
                    beginDriveClose();
                }
            }
            return;
        }
    } else {
        floor_wet_sec_ = 0;
    }

    // Do not evaluate flow protections while valve is closed or running a micro-leak test.
    if (valve_state_ != ValveState::OPEN ||
        test_state_ == MicroLeakTestState::CLOSING_FOR_TEST ||
        test_state_ == MicroLeakTestState::SETTLING ||
        test_state_ == MicroLeakTestState::MEASURING ||
        test_state_ == MicroLeakTestState::REOPENING) {
        burst_sec_ = 0;
        continuous_flow_sec_ = 0;
        return;
    }

    if (!in.flow.valid) {
        return;
    }

    const float abs_flow = std::fabs(in.flow.flow_lpm);

    // 2. Burst / catastrophic high-flow protection
    if (abs_flow >= cfg_.burst_flow_lpm) {
        burst_sec_ += dt_sec;
        if (burst_sec_ >= cfg_.burst_duration_sec) {
            alert_ = LeakAlert::BURST_FLOW;
            if (cfg_.auto_shutoff) {
                beginDriveClose();
            }
            return;
        }
    } else {
        burst_sec_ = 0;
    }

    // 3. Continuous flow protection (home vs away threshold)
    if (abs_flow >= cfg_.continuous_flow_min_lpm) {
        continuous_flow_sec_ += dt_sec;
        const uint32_t limit = cfg_.away_mode ? cfg_.continuous_away_sec : cfg_.continuous_home_sec;
        if (continuous_flow_sec_ >= limit) {
            alert_ = LeakAlert::CONTINUOUS_FLOW;
            if (cfg_.auto_shutoff) {
                beginDriveClose();
            }
        }
    } else {
        continuous_flow_sec_ = 0;
    }
}

}  // namespace stillat
