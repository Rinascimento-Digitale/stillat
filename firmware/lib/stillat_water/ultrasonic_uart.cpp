#include "ultrasonic_uart.h"

#include <cmath>
#include <cstring>

namespace stillat {

namespace {

uint8_t xorChecksum(const uint8_t* data, size_t len) {
    uint8_t acc = 0;
    for (size_t i = 0; i < len; ++i) {
        acc ^= data[i];
    }
    return acc;
}

uint32_t readU32LE(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

int32_t readI32LE(const uint8_t* p) {
    return static_cast<int32_t>(readU32LE(p));
}

int16_t readI16LE(const uint8_t* p) {
    return static_cast<int16_t>(static_cast<uint16_t>(p[0]) |
                                (static_cast<uint16_t>(p[1]) << 8));
}

}  // namespace

bool UltrasonicUartSensor::encodeFrame(int32_t flow_ml_min, uint32_t total_ml, int16_t temp_x100,
                                       uint8_t flags, uint8_t out[kFrameSize]) {
    if (!out) {
        return false;
    }
    out[0] = 0xAA;
    out[1] = 0x55;
    const uint32_t f = static_cast<uint32_t>(flow_ml_min);
    out[2] = static_cast<uint8_t>(f & 0xFF);
    out[3] = static_cast<uint8_t>((f >> 8) & 0xFF);
    out[4] = static_cast<uint8_t>((f >> 16) & 0xFF);
    out[5] = static_cast<uint8_t>((f >> 24) & 0xFF);

    out[6] = static_cast<uint8_t>(total_ml & 0xFF);
    out[7] = static_cast<uint8_t>((total_ml >> 8) & 0xFF);
    out[8] = static_cast<uint8_t>((total_ml >> 16) & 0xFF);
    out[9] = static_cast<uint8_t>((total_ml >> 24) & 0xFF);

    const uint16_t t = static_cast<uint16_t>(temp_x100);
    out[10] = static_cast<uint8_t>(t & 0xFF);
    out[11] = static_cast<uint8_t>((t >> 8) & 0xFF);

    out[12] = flags;
    out[13] = xorChecksum(out, kFrameSize - 1);
    return true;
}

bool UltrasonicUartSensor::feedBytes(const uint8_t* data, size_t len) {
    if (!data || len == 0) {
        return false;
    }
    bool updated = false;
    for (size_t i = 0; i < len; ++i) {
        const uint8_t b = data[i];
        if (pos_ == 0) {
            if (b == 0xAA) {
                buf_[pos_++] = b;
            }
        } else if (pos_ == 1) {
            if (b == 0x55) {
                buf_[pos_++] = b;
            } else if (b == 0xAA) {
                pos_ = 1;
                buf_[0] = 0xAA;
            } else {
                pos_ = 0;
            }
        } else {
            buf_[pos_++] = b;
            if (pos_ == kFrameSize) {
                if (tryParseBuffer()) {
                    updated = true;
                }
                pos_ = 0;
            }
        }
    }
    return updated;
}

bool UltrasonicUartSensor::tryParseBuffer() {
    const uint8_t expected = xorChecksum(buf_, kFrameSize - 1);
    if (buf_[kFrameSize - 1] != expected) {
        return false;
    }
    const int32_t flow_ml_min = readI32LE(&buf_[2]);
    const uint32_t total_ml = readU32LE(&buf_[6]);
    const int16_t temp_x100 = readI16LE(&buf_[10]);
    const uint8_t flags = buf_[12];

    FlowReading r;
    r.flow_lpm = static_cast<float>(flow_ml_min) / 1000.0f;
    r.total_liters = static_cast<double>(total_ml) / 1000.0;
    r.water_temp_c = static_cast<float>(temp_x100) / 100.0f;
    r.empty_pipe = (flags & 0x01) != 0;
    r.reverse_flow = (flags & 0x02) != 0;
    r.sensor_fault = (flags & 0x04) != 0;
    r.valid = !r.sensor_fault;
    last_ = r;
    return true;
}

bool UltrasonicUartSensor::pressureFromSensorVoltage(float v_sensor, float& out_bar) {
    if (v_sensor < 0.25f || v_sensor > 4.75f) {
        return false;
    }
    float bar = ((v_sensor - 0.5f) / 4.0f) * 10.0f;
    if (bar < 0.0f) {
        bar = 0.0f;
    }
    if (bar > 10.0f) {
        bar = 10.0f;
    }
    out_bar = bar;
    return true;
}

}  // namespace stillat
