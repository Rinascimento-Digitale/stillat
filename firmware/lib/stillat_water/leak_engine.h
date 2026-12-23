#pragma once

#include "water_types.h"
#include <cstdint>

namespace stillat {

class LeakEngine {
public:
    explicit LeakEngine(const ProtectionConfig& cfg = ProtectionConfig{});

    void setConfig(const ProtectionConfig& cfg) { cfg_ = cfg; }
    const ProtectionConfig& config() const { return cfg_; }

    // Manual commands (from button, Home Assistant, or Cloud)
    void requestOpen();
    void requestClose();
    bool startMicroLeakTest();
    void abortMicroLeakTest();
    void clearAlert();

    // Advance state machine by dt_sec (typically 1 s) and return motor drive command.
    ValveDrive tick(uint32_t dt_sec, const WaterInputs& in);

    ValveState valveState() const { return valve_state_; }
    LeakAlert alert() const { return alert_; }
    MicroLeakTestState microLeakTestState() const { return test_state_; }
    float lastTestDropBar() const { return last_test_drop_bar_; }
    uint32_t continuousFlowSeconds() const { return continuous_flow_sec_; }

private:
    void beginDriveOpen();
    void beginDriveClose();
    void updateValveActuator(uint32_t dt_sec, const WaterInputs& in);
    void updateMicroLeakTest(uint32_t dt_sec, const WaterInputs& in);
    void evaluateProtections(uint32_t dt_sec, const WaterInputs& in);

    ProtectionConfig cfg_;
    ValveState valve_state_ = ValveState::OPEN;
    ValveDrive drive_ = ValveDrive::IDLE;
    LeakAlert alert_ = LeakAlert::NONE;
    MicroLeakTestState test_state_ = MicroLeakTestState::IDLE;

    uint32_t valve_drive_sec_ = 0;
    uint32_t burst_sec_ = 0;
    uint32_t continuous_flow_sec_ = 0;
    uint32_t floor_wet_sec_ = 0;

    uint32_t test_timer_sec_ = 0;
    float test_start_pressure_bar_ = 0.0f;
    float last_test_drop_bar_ = 0.0f;
};

}  // namespace stillat
