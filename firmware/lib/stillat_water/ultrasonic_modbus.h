#pragma once

#include "ultrasonic_uart.h"
#include <cstddef>
#include <cstdint>

namespace stillat {

// Register layout profile for OEM RS485 Modbus RTU ultrasonic water meters.
// Defaults match common DN20 Modbus RTU ultrasonic meters (holding registers, big-endian IEEE-754 float or scaled int32).
struct ModbusRegisterMap {
    uint8_t slave_addr = 1;
    uint16_t start_reg = 0x0000;
    uint16_t reg_count = 6;        // [0..1] flow (float32 L/h), [2..3] total (float32 m3), [4] temp (int16 0.01C), [5] status
    float flow_to_lpm_scale = 1.0f / 60.0f;  // L/h -> L/min
    double total_to_liters_scale = 1000.0;   // m3 -> L
};

class UltrasonicModbusSensor : public FlowSensor {
public:
    explicit UltrasonicModbusSensor(const ModbusRegisterMap& map = ModbusRegisterMap{});

    const char* name() const override { return "ultrasonic_modbus"; }

    // Build an 8-byte Modbus RTU Read Holding Registers (0x03) request frame.
    size_t buildPollRequest(uint8_t out[8]) const;

    // Feed raw RS485 response bytes; returns true when a valid CRC-verified frame updates latest().
    bool feedBytes(const uint8_t* data, size_t len) override;
    FlowReading latest() const override { return last_; }

    static uint16_t crc16(const uint8_t* data, size_t len);
    static size_t encodeMockResponse(uint8_t slave_addr, float flow_lph, float total_m3,
                                     int16_t temp_x100, uint16_t status, uint8_t* out, size_t max_len);

private:
    bool tryParseResponse(const uint8_t* frame, size_t len);

    ModbusRegisterMap map_;
    uint8_t buf_[64] = {};
    size_t pos_ = 0;
    FlowReading last_{};
};

}  // namespace stillat
