#pragma once

#include "water_types.h"
#include <cstddef>
#include <cstdint>

namespace stillat {

class FlowSensor {
public:
    virtual ~FlowSensor() = default;
    virtual const char* name() const = 0;
    virtual bool feedBytes(const uint8_t* data, size_t len) = 0;
    virtual FlowReading latest() const = 0;
};

// Parses Stillat/OEM 14-byte ultrasonic ToF binary UART frames:
// [0..1]   0xAA 0x55 sync
// [2..5]   int32_t  flow_ml_per_min (LE)
// [6..9]   uint32_t total_ml (LE)
// [10..11] int16_t  temp_c_x100 (LE)
// [12]     uint8_t  flags (bit0=empty, bit1=reverse, bit2=fault)
// [13]     uint8_t  xor checksum of bytes [0..12]
class UltrasonicUartSensor : public FlowSensor {
public:
    static constexpr size_t kFrameSize = 14;

    const char* name() const override { return "ultrasonic_uart"; }
    bool feedBytes(const uint8_t* data, size_t len) override;
    FlowReading latest() const override { return last_; }

    static bool encodeFrame(int32_t flow_ml_min, uint32_t total_ml, int16_t temp_x100,
                            uint8_t flags, uint8_t out[kFrameSize]);

    // Convert 0.5-4.5V pressure transducer reading (after 10k/15k divider -> 0.30-2.70V at ADC)
    // back to bar (0..10 bar). Returns false on open/short wire fault.
    static bool pressureFromSensorVoltage(float v_sensor, float& out_bar);

private:
    bool tryParseBuffer();

    uint8_t buf_[kFrameSize] = {};
    size_t pos_ = 0;
    FlowReading last_{};
};

}  // namespace stillat
