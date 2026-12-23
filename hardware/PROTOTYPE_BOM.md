# Stillat Prototype BOM (DN20 / 3/4" Inline)

Bench and residential prototype bill of materials (~95–135 € total for single-unit samples; volume BOM drops significantly).

## Hydraulic Assembly (Potable Water Certified)

| Qty | Component | Specification | Est. Unit Price | Notes |
| :---: | :--- | :--- | :---: | :--- |
| 1 | Inline Ultrasonic Water Meter / Flow Module | **DN20 (3/4" BSP)**, ToF ultrasonic, 0.04–40+ L/min, **RS485 Modbus RTU** (9600 8N1), **CW511L lead-free brass** body (potable certified WRAS/KTW/DM 174), PN16 | 50–95 € | Default production choice: pre-calibrated OEM unit, immediate sample availability |
| 1 | 12V DC Motorized Ball Valve | DN20 (3/4" BSP), full-bore, 5-wire **CR05** (2-wire polarity-reverse drive + open/closed limit switch feedback), manual override lever, AISI 304 stainless or CW511L brass | 28–40 € | Full-bore avoids pressure drop; CR05 gives true position feedback |
| 1 | Pressure Transducer (0–10 bar) | G1/4" male, AISI 316L wetted part, 5V supply, 0.5–4.5V analog output | 10–15 € | Mount **downstream** of the valve for nightly micro-leak tests |
| 1 | Brass/Stainless Tee + Unions | 3/4" BSP tee with G1/4" female side port + 3/4" union nipples + PTFE tape / EPDM gaskets | 8–12 € | Potable CW511L brass or AISI 304 |

## Electronics Prototype (Breadboard / Perfboard before PCB v1)

| Qty | Component | Specification | Est. Unit Price | Notes |
| :---: | :--- | :--- | :---: | :--- |
| 1 | ESP32-C6-DevKitC-1 | ESP32-C6-WROOM-1-N4 (Wi-Fi 6, BLE disabled in firmware) | 8–10 € | Same MCU family as Spirat |
| 1 | DRV8871 Motor Driver Breakout | 6.5–45V H-bridge, 3.6A peak, programmable current limit (`R_ILIM`) | 4–6 € | Drives 12V ball valve cleanly with stall protection |
| 1 | SP3485 / MAX3485 RS485 Breakout (3.3V) | 3.3V half-duplex RS485 transceiver with DE/RE pin + 120 Ω termination | 2–3 € | Connects ESP32-C6 UART1 directly to the DN20 Modbus RTU ultrasonic meter |
| 1 | Buck Converter 12V → 5V | Switching step-down (≥ 1 A) | 2–3 € | Feeds DevKit 5V rail & pressure sensor 5V |
| 2 | Precision Resistors (0.1%) | 10 kΩ + 15 kΩ + 100 nF ceramic cap | < 1 € | Scales 0.5–4.5V pressure signal to 0.30–2.70V for ESP32-C6 ADC |
| 1 | 12V DC 2A Power Supply | Class II SELV certified wall adapter (5.5×2.1 mm barrel) | 8–10 € | Powers both valve motor and controller |
| 1 | Floor Leak Probe (Optional) | 2-wire stainless contact puck on 2 m cable | 3–5 € | Plugs into 2-pin terminal for instant shutoff |
| 1 | IP65 Junction Enclosure + Glands | ~115×90×55 mm polycarbonate box + PG7/PG9 cable glands | 8–12 € | Keeps electronics dry near plumbing |
