#include <unity.h>

#include "leak_engine.h"
#include "ultrasonic_modbus.h"
#include "ultrasonic_uart.h"

using namespace stillat;

void setUp() {}
void tearDown() {}

void test_ultrasonic_uart_frame_parse_and_checksum() {
    UltrasonicUartSensor sensor;
    uint8_t frame[UltrasonicUartSensor::kFrameSize];
    // 125 mL/min (0.125 L/min), 45200 mL (45.2 L), 18.45 C, no flags
    TEST_ASSERT_TRUE(UltrasonicUartSensor::encodeFrame(125, 45200, 1845, 0x00, frame));

    // Prepend garbage bytes to verify sync recovery
    uint8_t stream[UltrasonicUartSensor::kFrameSize + 3] = {0x00, 0xAA, 0x11};
    for (size_t i = 0; i < UltrasonicUartSensor::kFrameSize; ++i) {
        stream[i + 3] = frame[i];
    }

    TEST_ASSERT_TRUE(sensor.feedBytes(stream, sizeof(stream)));
    FlowReading r = sensor.latest();
    TEST_ASSERT_TRUE(r.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.125f, r.flow_lpm);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 45.2f, static_cast<float>(r.total_liters));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 18.45f, r.water_temp_c);
    TEST_ASSERT_FALSE(r.empty_pipe);
    TEST_ASSERT_FALSE(r.reverse_flow);

    // Corrupt checksum -> must be rejected
    frame[UltrasonicUartSensor::kFrameSize - 1] ^= 0xFF;
    TEST_ASSERT_FALSE(sensor.feedBytes(frame, sizeof(frame)));
}

void test_pressure_conversion_and_wire_fault() {
    float bar = -1.0f;
    TEST_ASSERT_TRUE(UltrasonicUartSensor::pressureFromSensorVoltage(0.5f, bar));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, bar);

    TEST_ASSERT_TRUE(UltrasonicUartSensor::pressureFromSensorVoltage(2.5f, bar));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.0f, bar);

    TEST_ASSERT_TRUE(UltrasonicUartSensor::pressureFromSensorVoltage(4.5f, bar));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f, bar);

    TEST_ASSERT_FALSE(UltrasonicUartSensor::pressureFromSensorVoltage(0.1f, bar));
    TEST_ASSERT_FALSE(UltrasonicUartSensor::pressureFromSensorVoltage(4.9f, bar));
}

void test_burst_flow_triggers_auto_shutoff() {
    ProtectionConfig cfg;
    cfg.burst_flow_lpm = 30.0f;
    cfg.burst_duration_sec = 5;
    LeakEngine engine(cfg);

    WaterInputs in;
    in.flow.valid = true;
    in.flow.flow_lpm = 38.0f;
    in.open_limit_hit = true;
    in.closed_limit_hit = false;

    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL(ValveDrive::IDLE, engine.tick(1, in));
        TEST_ASSERT_EQUAL(LeakAlert::NONE, engine.alert());
    }
    TEST_ASSERT_EQUAL(ValveDrive::DRIVE_CLOSE, engine.tick(1, in));
    TEST_ASSERT_EQUAL(LeakAlert::BURST_FLOW, engine.alert());
    TEST_ASSERT_EQUAL(ValveState::CLOSING, engine.valveState());

    // Limit switch confirms valve closed
    in.open_limit_hit = false;
    in.closed_limit_hit = true;
    TEST_ASSERT_EQUAL(ValveDrive::IDLE, engine.tick(1, in));
    TEST_ASSERT_EQUAL(ValveState::CLOSED, engine.valveState());
}

void test_away_mode_continuous_low_flow_shutoff() {
    ProtectionConfig cfg;
    cfg.away_mode = true;
    cfg.continuous_flow_min_lpm = 0.08f;
    cfg.continuous_away_sec = 10;
    LeakEngine engine(cfg);

    WaterInputs in;
    in.flow.valid = true;
    in.flow.flow_lpm = 0.10f;  // Slow dripping / running toilet
    in.open_limit_hit = true;

    for (int i = 0; i < 9; ++i) {
        TEST_ASSERT_EQUAL(ValveDrive::IDLE, engine.tick(1, in));
    }
    TEST_ASSERT_EQUAL(ValveDrive::DRIVE_CLOSE, engine.tick(1, in));
    TEST_ASSERT_EQUAL(LeakAlert::CONTINUOUS_FLOW, engine.alert());
}

void test_micro_leak_pressure_decay_detects_pinhole_leak() {
    ProtectionConfig cfg;
    cfg.micro_leak_settle_sec = 3;
    cfg.micro_leak_measure_sec = 10;
    cfg.micro_leak_drop_bar = 0.15f;
    cfg.auto_shutoff_on_micro_leak = false;
    LeakEngine engine(cfg);

    WaterInputs in;
    in.flow.valid = true;
    in.flow.flow_lpm = 0.0f;
    in.pressure_valid = true;
    in.pressure_bar = 3.50f;
    in.open_limit_hit = true;
    in.closed_limit_hit = false;

    TEST_ASSERT_TRUE(engine.startMicroLeakTest());
    TEST_ASSERT_EQUAL(MicroLeakTestState::CLOSING_FOR_TEST, engine.microLeakTestState());

    // Valve finishes closing
    in.open_limit_hit = false;
    in.closed_limit_hit = true;
    engine.tick(1, in);
    TEST_ASSERT_EQUAL(MicroLeakTestState::SETTLING, engine.microLeakTestState());

    // Settling phase (3 s)
    engine.tick(3, in);
    TEST_ASSERT_EQUAL(MicroLeakTestState::MEASURING, engine.microLeakTestState());

    // Pressure drops by 0.25 bar over 10 s -> pinhole leak!
    in.pressure_bar = 3.25f;
    ValveDrive drv = engine.tick(10, in);
    TEST_ASSERT_EQUAL(LeakAlert::MICRO_LEAK, engine.alert());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.25f, engine.lastTestDropBar());
    TEST_ASSERT_EQUAL(ValveDrive::DRIVE_OPEN, drv);
    TEST_ASSERT_EQUAL(MicroLeakTestState::REOPENING, engine.microLeakTestState());

    // Valve finishes reopening
    in.open_limit_hit = true;
    in.closed_limit_hit = false;
    engine.tick(1, in);
    TEST_ASSERT_EQUAL(ValveState::OPEN, engine.valveState());
    TEST_ASSERT_EQUAL(MicroLeakTestState::LAST_FAIL, engine.microLeakTestState());
}

void test_floor_sensor_and_valve_watchdog_fault() {
    ProtectionConfig cfg;
    cfg.floor_debounce_sec = 2;
    cfg.valve_timeout_sec = 5;
    LeakEngine engine(cfg);

    WaterInputs in;
    in.floor_leak_wet = true;
    in.open_limit_hit = true;
    in.closed_limit_hit = false;

    TEST_ASSERT_EQUAL(ValveDrive::IDLE, engine.tick(1, in));
    TEST_ASSERT_EQUAL(ValveDrive::DRIVE_CLOSE, engine.tick(1, in));
    TEST_ASSERT_EQUAL(LeakAlert::FLOOR_SENSOR, engine.alert());

    // Simulate seized valve: closed_limit_hit never asserts
    in.open_limit_hit = false;
    in.closed_limit_hit = false;
    TEST_ASSERT_EQUAL(ValveDrive::IDLE, engine.tick(5, in));
    TEST_ASSERT_EQUAL(ValveState::FAULT, engine.valveState());
    TEST_ASSERT_EQUAL(LeakAlert::VALVE_FAULT, engine.alert());
}

void test_ultrasonic_modbus_rtu_poll_and_parse() {
    UltrasonicModbusSensor modbus;
    uint8_t req[8] = {};
    TEST_ASSERT_EQUAL(8, modbus.buildPollRequest(req));
    TEST_ASSERT_EQUAL_UINT8(0x01, req[0]);
    TEST_ASSERT_EQUAL_UINT8(0x03, req[1]);
    TEST_ASSERT_EQUAL_UINT16(UltrasonicModbusSensor::crc16(req, 6),
                             static_cast<uint16_t>(req[6] | (req[7] << 8)));

    // 180.0 L/h (= 3.0 L/min), 1.250 m3 (= 1250.0 L), 19.20 C, status OK
    uint8_t resp[20] = {};
    size_t n = UltrasonicModbusSensor::encodeMockResponse(1, 180.0f, 1.250f, 1920, 0x0000, resp, sizeof(resp));
    TEST_ASSERT_EQUAL(17, n);
    TEST_ASSERT_TRUE(modbus.feedBytes(resp, n));

    FlowReading r = modbus.latest();
    TEST_ASSERT_TRUE(r.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 3.0f, r.flow_lpm);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 1250.0f, static_cast<float>(r.total_liters));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 19.20f, r.water_temp_c);

    // Corrupt CRC -> must be rejected
    resp[n - 1] ^= 0x55;
    TEST_ASSERT_FALSE(modbus.feedBytes(resp, n));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_ultrasonic_uart_frame_parse_and_checksum);
    RUN_TEST(test_ultrasonic_modbus_rtu_poll_and_parse);
    RUN_TEST(test_pressure_conversion_and_wire_fault);
    RUN_TEST(test_burst_flow_triggers_auto_shutoff);
    RUN_TEST(test_away_mode_continuous_low_flow_shutoff);
    RUN_TEST(test_micro_leak_pressure_decay_detects_pinhole_leak);
    RUN_TEST(test_floor_sensor_and_valve_watchdog_fault);
    return UNITY_END();
}
