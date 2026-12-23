# Sensors, Valve & Protocols

## 1. Inline Ultrasonic Flow Sensor (`ultrasonic_uart`)

Stillat abstracts flow measurement behind `stillat::FlowSensor` so different OEM ultrasonic modules can be supported with zero changes to the safety engine or APIs.

### Recommended OEM Modules
- **Audiowell Ultrasonic Flow Module (DN15 / DN20 / DN25)** — Brass (CW511L lead-free) or PPSU body, integrated 1 MHz paired transducers + Time-of-Flight ASIC, UART (9600 8N1) or Modbus RTU output.
  - Typical range (DN20): **0.05 – 40 L/min** (Q1 = 0.05 L/min, Q3 = 2.5–4.0 m³/h)
  - Accuracy: ±2% (normal flow), ±5% (low flow)
  - Operating pressure: PN16 (up to 16 bar)
  - Water temperature: 1–50 °C (cold water) / up to 90 °C (hot variant)
- **Alternative ASIC DIY Path:** ScioSense **TDC-GP30** or TI **MSP430FR6047** paired with an OEM ultrasonic spool piece (DN20 brass tube with 2× 1 MHz transducers). Higher R&D effort, lower BOM cost at > 1,000 units/year.

### Stillat Binary UART Frame Protocol (`UltrasonicUartSensor`)
Default framing used by `UltrasonicUartSensor` (14 bytes, little-endian, 9600 8N1):

| Offset | Size | Field | Unit / Notes |
| :--- | :--- | :--- | :--- |
| 0 | 2 | Sync Header | `0xAA 0x55` |
| 2 | 4 | Instantaneous Flow | `int32_t` in **mL/min** (signed: negative = reverse flow) |
| 6 | 4 | Cumulative Volume | `uint32_t` in **mL** (monotonic totalizer) |
| 10 | 2 | Water Temperature | `int16_t` in **0.01 °C** (e.g. `1850` = 18.50 °C) |
| 12 | 1 | Status Flags | Bit 0: empty pipe, Bit 1: reverse flow, Bit 2: transducer fault |
| 13 | 1 | Checksum | XOR of bytes `[0..12]` |

OEM modules with custom UART/Modbus layouts (e.g. CJ/T 188 or Modbus RTU holding registers) can be added as additional `FlowSensor` implementations in `firmware/lib/stillat_water/`.

## 2. Motorized Ball Valve (12V DC, 5-Wire CR05)

- **Type:** Full-bore (full port) motorized ball valve, DN20 (3/4" BSP), stainless steel 304 or lead-free brass CW511L, EPDM/PTFE seats.
- **Wiring (CR05 standard):**
  - `RED` / `BLACK`: 12V DC reversible motor drive (H-bridge swaps polarity to open/close; internal micro-switches automatically cut motor current at end-of-travel).
  - `GREEN` (Common), `YELLOW` (Open feedback), `BLUE` (Closed feedback): dry-contact limit switches wired to ESP32-C6 GPIOs with internal pull-up + 100 nF RC debounce.
- **Manual Override:** External clutch button / lever on the actuator housing allows manual open/close during a complete power loss.

## 3. Downstream Pressure Transducer

- **Type:** G1/4" 316L stainless steel ceramic/piezoresistive pressure transducer, **0–10 bar** (0–1.0 MPa), 5V supply, **0.5–4.5 V** linear ratiometric output.
- **Conversion:**
  - `bar = ((V_sensor - 0.5) / 4.0) * 10.0`
  - On the ESP32-C6 (ADC max ~3.1 V with 11 dB attenuation), a precision **10 kΩ / 15 kΩ** (0.1%) resistor divider scales 0.5–4.5 V down to **0.30–2.70 V** safely inside the linear ADC range.
  - Fault detection: `V_sensor < 0.25 V` (open/shorted wire) or `V_sensor > 4.75 V` (over-range/disconnected GND).
