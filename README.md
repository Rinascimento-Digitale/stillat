# Stillat

**Open-hardware, high-sensitivity ultrasonic water monitor and smart shutoff valve.**

Stillat measures instantaneous water consumption down to **0.05 L/min**, detects both burst pipes and hidden **drop-by-drop micro-leaks** (via an automated nightly pressure-decay test), and automatically shuts off the main water line — even when Wi-Fi, Home Assistant, or the internet are down.

Built on the same open-hardware philosophy as [Spirat](https://github.com/Rinascimento-Digitale/spirat), each Stillat controller works in **three modes** out of the box:
1. **Local / Home Assistant** — Zero cloud, zero MQTT broker required. Discovered automatically via mDNS (`_stillat._tcp.local.`).
2. **Autonomous Open-Source Cloud** — Connects over TLS (port 443) to Stillat Cloud or your own self-hosted `docker compose` instance, with a mobile-first PWA.
3. **Hybrid** — Local LAN control for Home Assistant + remote cloud access simultaneously.

## Why Ultrasonic + Pressure?

- **Inline Time-of-Flight (ToF) Ultrasonic Flow Sensor:** No moving impeller, zero mechanical wear or limescale jamming, negligible pressure drop, water temperature included, and sensitivity down to ~0.05 L/min (3 L/h).
- **Downstream Pressure Transducer (0–10 bar):** Enables an automated nightly **micro-leak test** — closes the motorized ball valve for 3 minutes when no water is flowing and checks for pressure decay. Catches even a 1-drop/second pinhole leak invisible to flow sensors alone.
- **12V Motorized Full-Bore Ball Valve (5-wire CR05):** Draws power only during the ~6 s transition (0 W idle), zero water hammer, hardware limit-switch position feedback, and manual override handle.
- **On-Device Autonomous Protection:** Burst shutoff, continuous-flow timeout, Away Mode, and floor-sensor shutoff all execute locally on the ESP32-C6 without needing cloud or LAN connectivity.

## Repository Layout

- [`hardware/`](hardware/) — Prototype BOM, DN20 inline plumbing assembly, and ESP32-C6 PCB v1 specifications.
- [`firmware/`](firmware/) — Modular C++17 firmware (`FlowSensor` drivers, `LeakEngine` safety state machine, ESP32-C6 main loop, and native Unity unit tests).
- [`cloud/`](cloud/) — Lightweight self-hostable open-source cloud server (Go) + embedded mobile-first PWA + `docker-compose.yml`.
- [`ha-integration/`](ha-integration/) — Local Home Assistant custom integration (`valve`, `sensor`, `binary_sensor`, `button`, `switch`) with Zeroconf discovery.
- [`docs/`](docs/) — System architecture, sensor/valve protocols, and EU compliance checklist (potable water, CE/RED, CRA).

## Quickstart

### 1. Run Firmware Safety & Protocol Unit Tests (no hardware required)
```bash
cd firmware
pio test -e native
```

### 2. Run the Open-Source Cloud locally
```bash
cd cloud
STILLAT_ALLOW_INSECURE_DEV=true go run ./cmd/stillat-cloud
# Open http://localhost:8080
```

### 3. Run Home Assistant Integration Tests
```bash
cd ha-integration
pytest
```

### 4. Build the DN20 Prototype
See [`hardware/PROTOTYPE_BOM.md`](hardware/PROTOTYPE_BOM.md) and [`hardware/SCHEMATIC_V1.md`](hardware/SCHEMATIC_V1.md).

## License

- Software (`firmware/`, `cloud/`, `ha-integration/`): **Apache-2.0**
- Hardware (`hardware/`): **CERN-OHL-S v2** (Strongly Reciprocal Open Hardware License)
