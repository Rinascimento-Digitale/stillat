#pragma once

#include <cstdint>

namespace stillat {

enum class ValveState : uint8_t {
    OPEN = 0,
    CLOSED,
    OPENING,
    CLOSING,
    FAULT
};

enum class ValveDrive : uint8_t {
    IDLE = 0,
    DRIVE_OPEN,
    DRIVE_CLOSE
};

enum class LeakAlert : uint8_t {
    NONE = 0,
    BURST_FLOW,
    CONTINUOUS_FLOW,
    MICRO_LEAK,
    FLOOR_SENSOR,
    VALVE_FAULT
};

enum class MicroLeakTestState : uint8_t {
    IDLE = 0,
    CLOSING_FOR_TEST,
    SETTLING,
    MEASURING,
    REOPENING,
    LAST_PASS,
    LAST_FAIL
};

struct FlowReading {
    float flow_lpm = 0.0f;         // Instantaneous flow in L/min (can be negative on reverse flow)
    double total_liters = 0.0;     // Cumulative totalizer in liters
    float water_temp_c = 0.0f;     // Water temperature from ultrasonic ToF
    bool empty_pipe = false;
    bool reverse_flow = false;
    bool sensor_fault = false;
    bool valid = false;
};

struct WaterInputs {
    FlowReading flow;
    float pressure_bar = 0.0f;     // Downstream pressure (0..10 bar)
    bool pressure_valid = false;
    bool floor_leak_wet = false;
    bool open_limit_hit = true;
    bool closed_limit_hit = false;
};

struct ProtectionConfig {
    bool auto_shutoff = true;
    bool away_mode = false;
    bool auto_shutoff_on_micro_leak = false;

    float burst_flow_lpm = 35.0f;
    uint32_t burst_duration_sec = 20;

    float continuous_flow_min_lpm = 0.08f;
    uint32_t continuous_home_sec = 45 * 60;
    uint32_t continuous_away_sec = 5 * 60;

    uint32_t micro_leak_settle_sec = 10;
    uint32_t micro_leak_measure_sec = 180;
    float micro_leak_drop_bar = 0.15f;

    uint32_t floor_debounce_sec = 2;
    uint32_t valve_timeout_sec = 12;
};

inline const char* valveStateToStr(ValveState s) {
    switch (s) {
        case ValveState::OPEN: return "open";
        case ValveState::CLOSED: return "closed";
        case ValveState::OPENING: return "opening";
        case ValveState::CLOSING: return "closing";
        case ValveState::FAULT: return "fault";
    }
    return "unknown";
}

inline const char* leakAlertToStr(LeakAlert a) {
    switch (a) {
        case LeakAlert::NONE: return "none";
        case LeakAlert::BURST_FLOW: return "burst_flow";
        case LeakAlert::CONTINUOUS_FLOW: return "continuous_flow";
        case LeakAlert::MICRO_LEAK: return "micro_leak";
        case LeakAlert::FLOOR_SENSOR: return "floor_sensor";
        case LeakAlert::VALVE_FAULT: return "valve_fault";
    }
    return "none";
}

inline const char* microLeakTestStateToStr(MicroLeakTestState s) {
    switch (s) {
        case MicroLeakTestState::IDLE: return "idle";
        case MicroLeakTestState::CLOSING_FOR_TEST: return "closing";
        case MicroLeakTestState::SETTLING: return "settling";
        case MicroLeakTestState::MEASURING: return "measuring";
        case MicroLeakTestState::REOPENING: return "reopening";
        case MicroLeakTestState::LAST_PASS: return "pass";
        case MicroLeakTestState::LAST_FAIL: return "fail";
    }
    return "idle";
}

}  // namespace stillat
