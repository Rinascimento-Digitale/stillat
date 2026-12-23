#include "ultrasonic_modbus.h"

#include <cstring>

namespace stillat {

namespace {

float readFloatBE(const uint8_t* p) {
    uint32_t u = (static_cast<uint32_t>(p[0]) << 24) |
                 (static_cast<uint32_t>(p[1]) << 16) |
                 (static_cast<uint32_t>(p[2]) << 8) |
                 static_cast<uint32_t>(p[3]);
    float f = 0.0f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
}

void writeFloatBE(uint8_t* p, float f) {
    uint32_t u = 0;
    std::memcpy(&u, &f, sizeof(u));
    p[0] = static_cast<uint8_t>((u >> 24) & 0xFF);
    p[1] = static_cast<uint8_t>((u >> 16) & 0xFF);
    p[2] = static_cast<uint8_t>((u >> 8) & 0xFF);
    p[3] = static_cast<uint8_t>(u & 0xFF);
}

uint16_t readU16BE(const uint8_t* p) {
    return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}

}  // namespace

UltrasonicModbusSensor::UltrasonicModbusSensor(const ModbusRegisterMap& map) : map_(map) {}

uint16_t UltrasonicModbusSensor::crc16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            if (crc & 0x0001) {
                crc = static_cast<uint16_t>((crc >> 1) ^ 0xA001);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

size_t UltrasonicModbusSensor::buildPollRequest(uint8_t out[8]) const {
    if (!out) {
        return 0;
    }
    out[0] = map_.slave_addr;
    out[1] = 0x03;  // Read Holding Registers
    out[2] = static_cast<uint8_t>((map_.start_reg >> 8) & 0xFF);
    out[3] = static_cast<uint8_t>(map_.start_reg & 0xFF);
    out[4] = static_cast<uint8_t>((map_.reg_count >> 8) & 0xFF);
    out[5] = static_cast<uint8_t>(map_.reg_count & 0xFF);
    const uint16_t crc = crc16(out, 6);
    out[6] = static_cast<uint8_t>(crc & 0xFF);         // CRC Lo
    out[7] = static_cast<uint8_t>((crc >> 8) & 0xFF);  // CRC Hi
    return 8;
}

size_t UltrasonicModbusSensor::encodeMockResponse(uint8_t slave_addr, float flow_lph, float total_m3,
                                                  int16_t temp_x100, uint16_t status, uint8_t* out,
                                                  size_t max_len) {
    constexpr size_t kByteCount = 12;
    constexpr size_t kFrameLen = 3 + kByteCount + 2;  // 17 bytes
    if (!out || max_len < kFrameLen) {
        return 0;
    }
    out[0] = slave_addr;
    out[1] = 0x03;
    out[2] = kByteCount;
    writeFloatBE(&out[3], flow_lph);
    writeFloatBE(&out[7], total_m3);
    const uint16_t t = static_cast<uint16_t>(temp_x100);
    out[11] = static_cast<uint8_t>((t >> 8) & 0xFF);
    out[12] = static_cast<uint8_t>(t & 0xFF);
    out[13] = static_cast<uint8_t>((status >> 8) & 0xFF);
    out[14] = static_cast<uint8_t>(status & 0xFF);
    const uint16_t crc = crc16(out, 3 + kByteCount);
    out[15] = static_cast<uint8_t>(crc & 0xFF);
    out[16] = static_cast<uint8_t>((crc >> 8) & 0xFF);
    return kFrameLen;
}

bool UltrasonicModbusSensor::feedBytes(const uint8_t* data, size_t len) {
    if (!data || len == 0) {
        return false;
    }
    const size_t expected_byte_count = static_cast<size_t>(map_.reg_count) * 2;
    const size_t expected_frame_len = 3 + expected_byte_count + 2;
    if (expected_frame_len > sizeof(buf_)) {
        return false;
    }

    bool updated = false;
    for (size_t i = 0; i < len; ++i) {
        const uint8_t b = data[i];
        if (pos_ == 0) {
            if (b == map_.slave_addr) {
                buf_[pos_++] = b;
            }
        } else if (pos_ == 1) {
            if (b == 0x03) {
                buf_[pos_++] = b;
            } else {
                pos_ = (b == map_.slave_addr) ? 1 : 0;
                if (pos_ == 1) buf_[0] = b;
            }
        } else if (pos_ == 2) {
            if (b == expected_byte_count) {
                buf_[pos_++] = b;
            } else {
                pos_ = 0;
            }
        } else {
            buf_[pos_++] = b;
            if (pos_ == expected_frame_len) {
                if (tryParseResponse(buf_, expected_frame_len)) {
                    updated = true;
                }
                pos_ = 0;
            }
        }
    }
    return updated;
}

bool UltrasonicModbusSensor::tryParseResponse(const uint8_t* frame, size_t len) {
    if (len < 17) {
        return false;
    }
    const uint16_t expected_crc = crc16(frame, len - 2);
    const uint16_t got_crc = static_cast<uint16_t>(frame[len - 2]) |
                             (static_cast<uint16_t>(frame[len - 1]) << 8);
    if (expected_crc != got_crc) {
        return false;
    }

    const float flow_raw = readFloatBE(&frame[3]);
    const float total_raw = readFloatBE(&frame[7]);
    const int16_t temp_x100 = static_cast<int16_t>(readU16BE(&frame[11]));
    const uint16_t status = readU16BE(&frame[13]);

    FlowReading r;
    r.flow_lpm = flow_raw * map_.flow_to_lpm_scale;
    r.total_liters = static_cast<double>(total_raw) * map_.total_to_liters_scale;
    r.water_temp_c = static_cast<float>(temp_x100) / 100.0f;
    r.empty_pipe = (status & 0x01) != 0;
    r.reverse_flow = (status & 0x02) != 0;
    r.sensor_fault = (status & 0x04) != 0;
    r.valid = !r.sensor_fault;
    last_ = r;
    return true;
}

}  // namespace stillat
