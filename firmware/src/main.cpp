#include <Arduino.h>
#include <ArduinoJson.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WebSocketsClient.h>
#include <WiFi.h>

#include "leak_engine.h"
#include "ultrasonic_modbus.h"
#include "ultrasonic_uart.h"

namespace {

// PCB v1 GPIO allocation (see hardware/SCHEMATIC_V1.md)
constexpr int kPressureAdcPin = 2;
constexpr int kFloorLeakAdcPin = 3;
constexpr int kFlowUartTxPin = 4;
constexpr int kFlowUartRxPin = 5;
constexpr int kValveIn1Pin = 6;
constexpr int kValveIn2Pin = 7;
constexpr int kStatusLedPin = 8;
constexpr int kUserBtnPin = 9;
constexpr int kValveOpenLsPin = 10;
constexpr int kValveClosedLsPin = 11;
constexpr int kRs485DeRePin = 18;  // Non-strapping GPIO on ESP32-C6-MINI-1-N4

constexpr float kPressureDividerRatio = 25.0f / 15.0f;  // 10k / 15k scales 4.5V -> 2.7V
constexpr uint32_t kTickIntervalMs = 1000;
constexpr uint32_t kWifiRetryIntervalMs = 15000;
constexpr uint32_t kCloudPushIntervalMs = 5000;
constexpr uint32_t kButtonResetHoldMs = 5000;

Preferences prefs;
WebServer httpServer(80);
DNSServer captiveDns;
WebSocketsClient cloudWs;

stillat::UltrasonicUartSensor ultrasonicUart;
stillat::UltrasonicModbusSensor ultrasonicModbus;
stillat::LeakEngine leakEngine;
stillat::WaterInputs lastInputs;

struct DeviceConfig {
    String wifi_ssid;
    String wifi_pass;
    String ap_pass;
    String device_id;
    String device_token;
    String mode = "both";  // "local", "cloud", "both"
    String cloud_host = "cloud.stillat.local";
    uint16_t cloud_port = 8080;
    bool cloud_tls = false;
    String sensor_driver = "ultrasonic_modbus";  // "ultrasonic_modbus", "ultrasonic_uart", "demo"
};

DeviceConfig cfg;
bool apMode = false;
bool cloudConnected = false;
uint32_t lastTickMs = 0;
uint32_t lastWifiRetryMs = 0;
uint32_t lastCloudPushMs = 0;
uint32_t btnPressedSinceMs = 0;

String makeDefaultDeviceId() {
    uint64_t mac = ESP.getEfuseMac();
    char buf[24];
    snprintf(buf, sizeof(buf), "stillat-%04x", static_cast<unsigned>(mac & 0xFFFF));
    return String(buf);
}

String makeRandomApPass() {
    char buf[17];
    static constexpr char kChars[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    for (int i = 0; i < 12; ++i) {
        buf[i] = kChars[esp_random() % (sizeof(kChars) - 1)];
    }
    buf[12] = '\0';
    return String(buf);
}

void loadConfig() {
    prefs.begin("stillat", false);
    cfg.wifi_ssid = prefs.getString("ssid", "");
    cfg.wifi_pass = prefs.getString("pass", "");
    cfg.ap_pass = prefs.getString("ap_pass", "");
    if (cfg.ap_pass.length() < 8) {
        cfg.ap_pass = makeRandomApPass();
        prefs.putString("ap_pass", cfg.ap_pass);
    }
    cfg.device_id = prefs.getString("dev_id", makeDefaultDeviceId());
    cfg.device_token = prefs.getString("dev_tok", "");
    cfg.mode = prefs.getString("mode", "both");
    cfg.cloud_host = prefs.getString("c_host", "cloud.stillat.local");
    cfg.cloud_port = prefs.getUShort("c_port", 8080);
    cfg.cloud_tls = prefs.getBool("c_tls", false);
    cfg.sensor_driver = prefs.getString("sensor", "ultrasonic_modbus");

    stillat::ProtectionConfig pcfg;
    pcfg.auto_shutoff = prefs.getBool("auto_shut", true);
    pcfg.away_mode = prefs.getBool("away", false);
    pcfg.auto_shutoff_on_micro_leak = prefs.getBool("micro_shut", false);
    pcfg.burst_flow_lpm = prefs.getFloat("burst_lpm", 35.0f);
    pcfg.continuous_home_sec = prefs.getUInt("cont_home", 45 * 60);
    pcfg.continuous_away_sec = prefs.getUInt("cont_away", 5 * 60);
    pcfg.micro_leak_drop_bar = prefs.getFloat("micro_bar", 0.15f);
    leakEngine.setConfig(pcfg);
    prefs.end();
}

void saveProtectionConfig(const stillat::ProtectionConfig& pcfg) {
    prefs.begin("stillat", false);
    prefs.putBool("auto_shut", pcfg.auto_shutoff);
    prefs.putBool("away", pcfg.away_mode);
    prefs.putBool("micro_shut", pcfg.auto_shutoff_on_micro_leak);
    prefs.putFloat("burst_lpm", pcfg.burst_flow_lpm);
    prefs.putUInt("cont_home", pcfg.continuous_home_sec);
    prefs.putUInt("cont_away", pcfg.continuous_away_sec);
    prefs.putFloat("micro_bar", pcfg.micro_leak_drop_bar);
    prefs.end();
}

void applyValveDrive(stillat::ValveDrive drive) {
    switch (drive) {
        case stillat::ValveDrive::DRIVE_OPEN:
            digitalWrite(kValveIn1Pin, HIGH);
            digitalWrite(kValveIn2Pin, LOW);
            break;
        case stillat::ValveDrive::DRIVE_CLOSE:
            digitalWrite(kValveIn1Pin, LOW);
            digitalWrite(kValveIn2Pin, HIGH);
            break;
        case stillat::ValveDrive::IDLE:
        default:
            digitalWrite(kValveIn1Pin, LOW);
            digitalWrite(kValveIn2Pin, LOW);
            break;
    }
}

stillat::WaterInputs sampleHardware() {
    stillat::WaterInputs in;
    if (cfg.sensor_driver == "demo") {
        static double demoTotal = 142.5;
        in.open_limit_hit = (leakEngine.valveState() == stillat::ValveState::OPEN ||
                             leakEngine.valveState() == stillat::ValveState::OPENING);
        in.closed_limit_hit = (leakEngine.valveState() == stillat::ValveState::CLOSED ||
                               leakEngine.valveState() == stillat::ValveState::CLOSING);
        in.flow.valid = true;
        in.flow.flow_lpm = 0.0f;
        in.flow.total_liters = demoTotal;
        in.flow.water_temp_c = 17.4f;
        in.pressure_valid = true;
        in.pressure_bar = 3.20f;
        in.floor_leak_wet = false;
        return in;
    }

    uint8_t rxBuf[64];
    if (cfg.sensor_driver == "ultrasonic_modbus") {
        uint8_t req[8];
        size_t reqLen = ultrasonicModbus.buildPollRequest(req);
        digitalWrite(kRs485DeRePin, HIGH);
        delayMicroseconds(100);
        Serial1.write(req, reqLen);
        Serial1.flush();
        delayMicroseconds(100);
        digitalWrite(kRs485DeRePin, LOW);

        const uint32_t waitStart = millis();
        while (millis() - waitStart < 80) {
            if (Serial1.available() > 0) {
                size_t n = Serial1.readBytes(rxBuf, min(static_cast<size_t>(Serial1.available()), sizeof(rxBuf)));
                if (ultrasonicModbus.feedBytes(rxBuf, n)) {
                    break;
                }
            }
            delay(2);
        }
        in.flow = ultrasonicModbus.latest();
    } else {
        while (Serial1.available() > 0) {
            size_t n = Serial1.readBytes(rxBuf, min(static_cast<size_t>(Serial1.available()), sizeof(rxBuf)));
            ultrasonicUart.feedBytes(rxBuf, n);
        }
        in.flow = ultrasonicUart.latest();
    }

    const uint32_t mv = analogReadMilliVolts(kPressureAdcPin);
    const float v_sensor = (static_cast<float>(mv) / 1000.0f) * kPressureDividerRatio;
    in.pressure_valid = stillat::UltrasonicUartSensor::pressureFromSensorVoltage(v_sensor, in.pressure_bar);

    const uint32_t floorMv = analogReadMilliVolts(kFloorLeakAdcPin);
    in.floor_leak_wet = (floorMv < 1200);

    in.open_limit_hit = (digitalRead(kValveOpenLsPin) == LOW);
    in.closed_limit_hit = (digitalRead(kValveClosedLsPin) == LOW);
    return in;
}

String buildStatusJson() {
    JsonDocument doc;
    doc["device_id"] = cfg.device_id;
    doc["sensor"] = cfg.sensor_driver;
    doc["connected"] = lastInputs.flow.valid;
    doc["valve_state"] = stillat::valveStateToStr(leakEngine.valveState());
    doc["flow_lpm"] = lastInputs.flow.flow_lpm;
    doc["total_liters"] = lastInputs.flow.total_liters;
    doc["water_temp_c"] = lastInputs.flow.water_temp_c;
    doc["pressure_bar"] = lastInputs.pressure_bar;
    doc["pressure_valid"] = lastInputs.pressure_valid;
    doc["floor_leak"] = lastInputs.floor_leak_wet;
    doc["alert"] = stillat::leakAlertToStr(leakEngine.alert());
    doc["micro_leak_test"] = stillat::microLeakTestStateToStr(leakEngine.microLeakTestState());
    doc["last_test_drop_bar"] = leakEngine.lastTestDropBar();
    doc["away_mode"] = leakEngine.config().away_mode;
    doc["auto_shutoff"] = leakEngine.config().auto_shutoff;
    doc["continuous_flow_sec"] = leakEngine.continuousFlowSeconds();

    String out;
    serializeJson(doc, out);
    return out;
}

void pushCloudState() {
    if (!cloudConnected) {
        return;
    }
    String payload = "{\"type\":\"state\",\"payload\":" + buildStatusJson() + "}";
    cloudWs.sendTXT(payload);
}

void applyCommandJson(const JsonDocument& doc) {
    if (doc["valve"].is<const char*>()) {
        String action = doc["valve"].as<String>();
        if (action == "open") {
            leakEngine.requestOpen();
        } else if (action == "close") {
            leakEngine.requestClose();
        }
    }
    if (doc["micro_leak_test"].is<const char*>()) {
        String action = doc["micro_leak_test"].as<String>();
        if (action == "start") {
            leakEngine.startMicroLeakTest();
        } else if (action == "abort") {
            leakEngine.abortMicroLeakTest();
        }
    }
    if (doc["clear_alert"].is<bool>() && doc["clear_alert"].as<bool>()) {
        leakEngine.clearAlert();
    }

    bool cfgChanged = false;
    stillat::ProtectionConfig pcfg = leakEngine.config();
    if (doc["away_mode"].is<bool>()) {
        pcfg.away_mode = doc["away_mode"].as<bool>();
        cfgChanged = true;
    }
    if (doc["auto_shutoff"].is<bool>()) {
        pcfg.auto_shutoff = doc["auto_shutoff"].as<bool>();
        cfgChanged = true;
    }
    if (doc["auto_shutoff_on_micro_leak"].is<bool>()) {
        pcfg.auto_shutoff_on_micro_leak = doc["auto_shutoff_on_micro_leak"].as<bool>();
        cfgChanged = true;
    }
    if (cfgChanged) {
        leakEngine.setConfig(pcfg);
        saveProtectionConfig(pcfg);
    }
}

void setupHttpRoutes() {
    httpServer.on("/api/v1/status", HTTP_GET, []() {
        httpServer.send(200, "application/json", buildStatusJson());
    });

    httpServer.on("/api/v1/valve", HTTP_POST, []() {
        JsonDocument doc;
        if (deserializeJson(doc, httpServer.arg("plain")) != DeserializationError::Ok) {
            httpServer.send(400, "application/json", "{\"error\":\"invalid json\"}");
            return;
        }
        String action = doc["action"] | "";
        if (action == "open") {
            leakEngine.requestOpen();
        } else if (action == "close") {
            leakEngine.requestClose();
        } else {
            httpServer.send(400, "application/json", "{\"error\":\"action must be open or close\"}");
            return;
        }
        httpServer.send(200, "application/json", buildStatusJson());
    });

    httpServer.on("/api/v1/test/microleak", HTTP_POST, []() {
        JsonDocument doc;
        deserializeJson(doc, httpServer.arg("plain"));
        String action = doc["action"] | "start";
        if (action == "abort") {
            leakEngine.abortMicroLeakTest();
        } else if (!leakEngine.startMicroLeakTest()) {
            httpServer.send(409, "application/json", "{\"error\":\"valve must be open and idle\"}");
            return;
        }
        httpServer.send(200, "application/json", buildStatusJson());
    });

    httpServer.on("/api/v1/config", HTTP_POST, []() {
        JsonDocument doc;
        if (deserializeJson(doc, httpServer.arg("plain")) != DeserializationError::Ok) {
            httpServer.send(400, "application/json", "{\"error\":\"invalid json\"}");
            return;
        }
        applyCommandJson(doc);
        httpServer.send(200, "application/json", buildStatusJson());
    });

    httpServer.on("/api/v1/alert/clear", HTTP_POST, []() {
        leakEngine.clearAlert();
        httpServer.send(200, "application/json", buildStatusJson());
    });

    httpServer.begin();
}

void startProvisioningAp() {
    apMode = true;
    WiFi.mode(WIFI_AP);
    String ssid = "Stillat-" + cfg.device_id.substring(cfg.device_id.length() > 4 ? cfg.device_id.length() - 4 : 0);
    WiFi.softAP(ssid.c_str(), cfg.ap_pass.c_str());
    captiveDns.start(53, "*", WiFi.softAPIP());
    Serial.printf("[stillat] Provisioning AP '%s' started (IP %s)\n",
                  ssid.c_str(), WiFi.softAPIP().toString().c_str());
}

void setupCloudUplink() {
    if (cfg.mode == "local" || cfg.cloud_host.isEmpty()) {
        return;
    }
    String path = "/ws/device?id=" + cfg.device_id + "&token=" + cfg.device_token;
    if (cfg.cloud_tls) {
        cloudWs.beginSSL(cfg.cloud_host.c_str(), cfg.cloud_port, path.c_str());
    } else {
        cloudWs.begin(cfg.cloud_host.c_str(), cfg.cloud_port, path.c_str());
    }
    cloudWs.setReconnectInterval(5000);
    cloudWs.onEvent([](WStype_t type, uint8_t* payload, size_t len) {
        switch (type) {
            case WStype_CONNECTED:
                cloudConnected = true;
                pushCloudState();
                break;
            case WStype_DISCONNECTED:
                cloudConnected = false;
                break;
            case WStype_TEXT: {
                JsonDocument doc;
                if (deserializeJson(doc, payload, len) == DeserializationError::Ok) {
                    applyCommandJson(doc);
                    pushCloudState();
                }
                break;
            }
            default:
                break;
        }
    });
}

}  // namespace

void setup() {
    // Wi-Fi only product: keep Bluetooth completely disabled (zero BLE SIG qualification fee).
    btStop();

    Serial.begin(115200);
    Serial1.begin(9600, SERIAL_8N1, kFlowUartRxPin, kFlowUartTxPin);

    pinMode(kValveIn1Pin, OUTPUT);
    pinMode(kValveIn2Pin, OUTPUT);
    digitalWrite(kValveIn1Pin, LOW);
    digitalWrite(kValveIn2Pin, LOW);
    pinMode(kRs485DeRePin, OUTPUT);
    digitalWrite(kRs485DeRePin, LOW);

    pinMode(kStatusLedPin, OUTPUT);
    pinMode(kUserBtnPin, INPUT_PULLUP);
    pinMode(kValveOpenLsPin, INPUT_PULLUP);
    pinMode(kValveClosedLsPin, INPUT_PULLUP);
    analogReadResolution(12);

    loadConfig();
    setupHttpRoutes();

    if (cfg.wifi_ssid.isEmpty()) {
        startProvisioningAp();
    } else {
        WiFi.mode(WIFI_STA);
        WiFi.begin(cfg.wifi_ssid.c_str(), cfg.wifi_pass.c_str());
        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
            delay(100);
        }
        if (WiFi.status() == WL_CONNECTED) {
            if (MDNS.begin(cfg.device_id.c_str())) {
                MDNS.addService("stillat", "tcp", 80);
            }
            setupCloudUplink();
        }
    }
}

void loop() {
    if (apMode) {
        captiveDns.processNextRequest();
    } else {
        if (WiFi.status() != WL_CONNECTED && millis() - lastWifiRetryMs >= kWifiRetryIntervalMs) {
            lastWifiRetryMs = millis();
            WiFi.reconnect();
        }
        if (cfg.mode != "local") {
            cloudWs.loop();
        }
    }

    httpServer.handleClient();

    // Physical button: short press toggles valve / clears alert, 5s hold starts provisioning AP.
    if (digitalRead(kUserBtnPin) == LOW) {
        if (btnPressedSinceMs == 0) {
            btnPressedSinceMs = millis();
        } else if (!apMode && millis() - btnPressedSinceMs >= kButtonResetHoldMs) {
            startProvisioningAp();
        }
    } else if (btnPressedSinceMs != 0) {
        const uint32_t held = millis() - btnPressedSinceMs;
        btnPressedSinceMs = 0;
        if (held > 50 && held < kButtonResetHoldMs) {
            if (leakEngine.alert() != stillat::LeakAlert::NONE) {
                leakEngine.clearAlert();
            } else if (leakEngine.valveState() == stillat::ValveState::OPEN) {
                leakEngine.requestClose();
            } else {
                leakEngine.requestOpen();
            }
        }
    }

    if (millis() - lastTickMs >= kTickIntervalMs) {
        lastTickMs = millis();
        lastInputs = sampleHardware();
        const stillat::ValveDrive drive = leakEngine.tick(1, lastInputs);
        applyValveDrive(drive);

        digitalWrite(kStatusLedPin, leakEngine.alert() != stillat::LeakAlert::NONE ? HIGH : LOW);

        if (cloudConnected && millis() - lastCloudPushMs >= kCloudPushIntervalMs) {
            lastCloudPushMs = millis();
            pushCloudState();
        }
    }
}
