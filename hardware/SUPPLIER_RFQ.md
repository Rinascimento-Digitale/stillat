# Supplier RFQ Checklist — Stillat DN20 Prototype

Ready-to-send specification for sourcing the **DN20 (3/4") RS485 Modbus RTU Ultrasonic Water Meter** + **12V CR05 Motorized Ball Valve** (e.g. Audiowell / Endrich / verified Alibaba OEM factories).

## 1. Ultrasonic Water Flow Sensor / Meter (Primary Target)

Copy-paste RFQ message:

> Hello, we are developing an EU residential smart water monitor and need **2 evaluation samples** of a **DN20 (G3/4" BSP)** inline ultrasonic water flow meter/module with the following specifications:
> - **Technology:** Time-of-Flight (ToF) ultrasonic, no moving parts.
> - **Diameter & Thread:** DN20, G3/4" BSP male (or union nuts to 3/4" BSP female).
> - **Wetted Body Material:** Lead-free brass (**CW511L / DZR**) — or WRAS/KTW-certified PPSU if brass is unavailable.
> - **Sensitivity:** Minimum flow Q1 ≤ 0.05 L/min (≤ 3 L/h), nominal Q3 ≥ 2.5 m³/h, pressure rating ≥ PN16 (16 bar).
> - **Interface:** **RS485 Modbus RTU** (9600 8N1) with external DC power (5–12V DC, continuous polling at 1 Hz without draining an internal battery).
> - **Documentation required before order:**
>   1. Full **Modbus RTU register map PDF** (instantaneous flow, cumulative volume, water temperature, status/fault flags).
>   2. Potable water material compliance declaration (**EU 2020/2184 / DM 174 / KTW / WRAS / ACS**).
>   3. Sample price + DHL/FedEx shipping to Italy and MOQ / unit price at 100 and 500 pcs.

## 2. 12V Motorized Ball Valve (CR05)

- **Size:** DN20 (3/4" BSP female), **full-bore** (full port, 20 mm internal passage).
- **Body:** AISI 304 stainless steel or CW511L lead-free brass, EPDM/PTFE seals (potable water rated, PN16).
- **Actuator:** 12V DC, **5-wire CR05** (2-wire polarity-reverse drive + 3-wire open/closed limit switch feedback), **manual override clutch/handle**, IP65 housing.

## 3. Downstream Pressure Transducer

- **Range:** 0–10 bar (0–1.0 MPa), **G1/4" male** thread, AISI 316L stainless steel wetted part, 5V DC supply, **0.5–4.5 V** linear output, waterproof Packard/cable pigtail.
