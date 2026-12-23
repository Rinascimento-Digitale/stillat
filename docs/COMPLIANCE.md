# EU Commercialization & Compliance Checklist

Before selling finished Stillat units in the European Union:

## 1. Potable Water Contact Compliance (CRITICAL)
Unlike HVAC controllers, Stillat sits directly on the domestic drinking-water supply line. Wetted parts (valve body, seals, ultrasonic spool, pressure sensor port, tee fitting) must comply with:
- **EU Drinking Water Directive (EU 2020/2184)** — EU positive lists for metallic, organic, and elastomeric materials in contact with drinking water.
- **Italy: DM 174/2004** (materiali e oggetti utilizzati negli impianti fissi di captazione, trattamento, adduzione e distribuzione delle acque destinate al consumo umano).
- **Major EU National Marks:** **KTW-BWGL / DVGW** (Germany), **ACS** (France), **WRAS** (UK).
- **Practical Strategy:** **Do NOT custom-cast wetted parts.** Source pre-certified OEM hydraulic components (CW511L lead-free brass, AISI 304/316L stainless steel, or WRAS/KTW-certified PPSU with EPDM/PTFE seals) and keep manufacturer Material Compliance Declarations & test certificates in the Technical File.
- **Pressure Safety:** Ensure all wetted assemblies are rated at least **PN16** (16 bar nominal, burst > 40 bar) for domestic lines (typical 2–6 bar, max 10 bar).

## 2. CE Marking (Hardware, Radio & Safety)
- **RED (2014/53/EU):** Use the pre-certified `ESP32-C6-MINI-1-N4` module following Espressif's antenna keep-out guidelines.
- **Wi-Fi Only (Zero Bluetooth / BLE):**
  - Keep Bluetooth/BLE **completely disabled in firmware** (`btStop()`, zero BLE stack compiled/used) and **never mention Bluetooth/BLE** in marketing, docs, or packaging.
  - Avoids the **$12,000 USD Bluetooth SIG per-product qualification fee**; onboard via standard Wi-Fi QR code (`WIFI:T:WPA;S:...;P:...;;`) + Captive Portal.
- **EMC (EN 301 489-1 / -17 & EN 61000):** Radiated/conducted emissions and immunity testing on the finished controller + 12V PSU + motorized valve in an accredited lab (~2,500–5,000 € one-time).
- **LVD (2014/35/EU):** Power Stillat from a pre-certified external **12V DC 2A Class II SELV** adapter so the controller enclosure contains only SELV low-voltage circuits.
- **Ingress Protection:** Target **IP54** (or **IP65** with cable glands) on the controller enclosure since it is installed near plumbing.
- **RoHS (2011/65/EU)** & **GPSR (EU 2023/988):** Lead-free PCBA, RoHS BOM declarations, risk assessment (including safe manual water override), installation manual in target languages, batch/serial traceability.

## 3. RED Cybersecurity (EN 18031-1) & EU Cyber Resilience Act (CRA, Reg. EU 2024/2847)
- **Hardware Secure Boot & Flash Encryption:** Enable ESP32-C6 Secure Boot v2 + Flash Encryption on commercial CE units, reserving **64 KB** for the signed bootloader (`partition-table.csv` at offset **`0x10000`**) and leaving eFuse slot **`KEY1`** open for user BYOK signing.
- **Unique Per-Device Credentials:** Provision a unique SoftAP WPA2 key and unique Cloud token per board in NVS at factory flash time (printed on the QR label).
- **Maker / Dev Kit Edition:** Offer an unfused evaluation unit for Home Assistant tinkerers who want to flash custom firmware (e.g. ESPHome).
- **SBOM & Security Updates:** Publish CycloneDX/SPDX SBOM per release, `SECURITY.md`, and signed OTA updates for at least 5 years.

## 4. WEEE / RAEE & GDPR
- Register in the national producer registry (Italy: Registro AEE) and mark with the crossed-out wheeled bin symbol.
- Host Stillat Cloud user data in the EU with self-service account/device deletion.
