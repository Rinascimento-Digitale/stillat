# Stillat System Architecture

Stillat splits the product into two clean domains:
1. **Pre-certified Potable Hydraulic Assembly (OEM wetted parts)** — DN20 (3/4") inline ultrasonic flow tube, 12V motorized full-bore ball valve with limit switches, and G1/4" stainless pressure transducer.
2. **Open-Hardware ESP32-C6 Control Unit** — Wi-Fi-only (`btStop()`) controller running an autonomous on-device leak protection engine, a local HTTP/mDNS API for Home Assistant, and an optional WSS TLS uplink to Stillat Cloud.

## Block Diagram

```text
  Mains Water IN (3/4" DN20)
         │
         ▼
  ┌─────────────────────────┐
  │ 12V Motorized Ball Valve│◄── DRV8871 H-Bridge (OPEN / CLOSE)
  │ (Full-bore, 5-wire CR05)│──► Limit Switches (OPEN_LS / CLOSED_LS)
  └───────────┬─────────────┘
              │
              ▼
  ┌─────────────────────────┐
  │ Inline Ultrasonic Flow  │──► UART (9600 8N1) -> Flow (L/min), Volume (L), Temp (°C)
  │ Module (ToF, >=0.05 L/m)│
  └───────────┬─────────────┘
              │
              ▼
  ┌─────────────────────────┐
  │ G1/4" Pressure Sensor   │──► 0.5–4.5 V -> Divider/RC -> ESP32-C6 ADC (0–10 bar)
  │ (Downstream of valve!)  │
  └───────────┬─────────────┘
              │
              ▼
  House Water Distribution
```

> **Plumbing order matters:** The pressure transducer **must** be installed **downstream** of the motorized ball valve so that when the valve closes during a nightly micro-leak test, the transducer measures the isolated household plumbing pressure.

## On-Device Autonomous Safety Engine (`LeakEngine`)

All protection rules run deterministically on the ESP32-C6 at 1 Hz, independent of Wi-Fi or cloud availability:

1. **Burst / High-Flow Protection:**
   - Default threshold: `flow >= 35.0 L/min` sustained for `>= 20 s`.
   - Action: Immediate valve close + `BURST_FLOW` alert.
2. **Continuous Flow Protection (Forgotten Tap / Running Toilet):**
   - Home mode default: `flow >= 0.08 L/min` sustained for `>= 45 min`.
   - Away mode default: `flow >= 0.08 L/min` sustained for `>= 5 min`.
   - Action: Valve close + `CONTINUOUS_FLOW` alert.
3. **Automated Nightly Micro-Leak Pressure Test:**
   - Triggered on schedule (e.g. 03:00 local time when flow has been `0.00 L/min` for at least 10 minutes) or manually via API/HA.
   - State machine:
     1. `CLOSING_FOR_TEST`: closes the motorized valve.
     2. `SETTLING` (10 s): lets line pressure stabilize after closure.
     3. `MEASURING` (180 s): records `start_pressure_bar` and tracks minimum/final `end_pressure_bar`.
     4. `REOPENING`: reopens the valve (unless `auto_shutoff_on_micro_leak` is enabled and a drop was detected).
   - If `(start_pressure_bar - end_pressure_bar) >= 0.15 bar` (configurable), raises `MICRO_LEAK` alert.
   - Any manual `OPEN` command immediately aborts the test and reopens the valve.
4. **External Floor Leak Probe:**
   - Optional 2-wire resistive/contact floor sensor connected to `GPIO_LEAK_PROBE`.
   - Debounced (2 s) wet detection triggers immediate valve close + `FLOOR_SENSOR` alert.
5. **Valve Actuator Watchdog:**
   - If the target limit switch (`OPEN_LS` or `CLOSED_LS`) does not assert within `12 s` of motor drive, power is cut to the H-bridge and `ValveState::FAULT` is raised (prevents motor burnout on a seized valve).

## Connectivity Modes

- **Local API (Home Assistant):** HTTP JSON server on port 80 with mDNS advertisement `_stillat._tcp.local.`.
  - `GET /api/v1/status` — live telemetry, valve state, alert status, micro-leak test state.
  - `POST /api/v1/valve` — `{"action": "open" | "close"}`.
  - `POST /api/v1/test/microleak` — starts or aborts a pressure-decay micro-leak test.
  - `POST /api/v1/config` — updates `away_mode`, `auto_shutoff`, and protection thresholds.
  - `POST /api/v1/alert/clear` — clears latched alert after inspection.
- **Open-Source Cloud:** Outbound WebSocket over TLS (`wss://.../ws/device?id=...&token=...`) sending 1 Hz / on-change state frames and receiving valve/config/test commands.
