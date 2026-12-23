# Stillat PCB v1 Pinout & Schematic Summary

## ESP32-C6-MINI-1-N4 GPIO Allocation

| GPIO | Function | Direction | Notes |
| :---: | :--- | :---: | :--- |
| `GPIO2` | `PRESSURE_ADC` | Analog In | ADC1_CH2; 10k/15k divider from 0.5–4.5V (0–10 bar) |
| `GPIO3` | `FLOOR_LEAK_ADC` | Analog/Dig In | ADC1_CH3; active-low wet contact (< 50 kΩ) |
| `GPIO4` | `FLOW_UART_TX` | Output | UART1 TX to ultrasonic module (via BSS138) |
| `GPIO5` | `FLOW_UART_RX` | Input | UART1 RX from ultrasonic module (via BSS138) |
| `GPIO6` | `VALVE_IN1` | Output | DRV8871 IN1 (10 kΩ pull-down; HIGH/LOW = OPEN) |
| `GPIO7` | `VALVE_IN2` | Output | DRV8871 IN2 (10 kΩ pull-down; LOW/HIGH = CLOSE) |
| `GPIO8` | `STATUS_LED` | Output | Single addressable RGB LED (WS2812B) |
| `GPIO9` | `USER_BTN` | Input | Boot/User tactile switch (active-low, internal pull-up) |
| `GPIO10` | `VALVE_OPEN_LS` | Input | Limit switch: LOW when valve fully OPEN |
| `GPIO11` | `VALVE_CLOSED_LS` | Input | Limit switch: LOW when valve fully CLOSED |
| `GPIO18` | `RS485_DE_RE` | Output | SP3485 direction control (LOW = RX, HIGH = TX; non-strapping pin) |
| `GPIO12/13` | `USB_D- / USB_D+` | I/O | Native USB-C programming & serial console |

## DRV8871 Truth Table (Motorized Ball Valve)

| `VALVE_IN1` | `VALVE_IN2` | Action |
| :---: | :---: | :--- |
| `LOW` | `LOW` | Coast / Idle (0 W) |
| `HIGH` | `LOW` | Drive Valve **OPEN** (stop when `VALVE_OPEN_LS == LOW` or 12 s watchdog) |
| `LOW` | `HIGH` | Drive Valve **CLOSE** (stop when `VALVE_CLOSED_LS == LOW` or 12 s watchdog) |
| `HIGH` | `HIGH` | Brake (unused) |

## Connectors

- **`J1` (Power In, 2-pin 5.08 mm):** Pin 1 `+12V_IN`, Pin 2 `GND`
- **`J2` (Valve Motor, 2-pin 5.08 mm):** Pin 1 `MOT_A` (CR05 Red), Pin 2 `MOT_B` (CR05 Black)
- **`J3` (Valve Limit Switches, 3-pin JST-XH):** Pin 1 `GND` (Green), Pin 2 `OPEN_LS` (Yellow), Pin 3 `CLOSED_LS` (Blue)
- **`J4` (Ultrasonic Meter RS485, 4-pin 3.5 mm):** Pin 1 `+5V/+12V` (jumper selectable), Pin 2 `GND`, Pin 3 `RS485_A`, Pin 4 `RS485_B`
- **`J5` (Pressure Sensor, 3-pin JST-XH):** Pin 1 `+5V`, Pin 2 `GND`, Pin 3 `SIG`
- **`J6` (Floor Leak Probe, 2-pin 3.5 mm):** Pin 1 `PROBE_SIG`, Pin 2 `GND`
