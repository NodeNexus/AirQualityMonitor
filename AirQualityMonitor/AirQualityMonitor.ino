/*
 * ESP32 air quality monitor
 * MQ135 gas sensor and DHT22, shown on a page the board serves itself.
 *
 * An MQ135 is not a calibrated AQI instrument. This sketch reports a relative
 * index: 100 is the cleanest air seen since start-up, 200 is twice that signal.
 */
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include "page.h"

const char *AP_SSID = "AirQuality-ESP32";
const char *AP_PASSWORD = "change-me-123";  // 8 characters or more

constexpr uint8_t MQ135_PIN = 34;  // ADC1, through a 10k/20k divider (the module outputs up to 5 V)
constexpr uint8_t DHT_PIN = 4;     // GPIO34-39 are input-only and cannot talk to a DHT22

constexpr uint32_t SAMPLE_MS = 2000;   // the DHT22 needs 2 s between reads
constexpr uint32_t WARMUP_MS = 60000;  // readings drift while the MQ135 heater warms up
constexpr uint32_t MIN_GAS_MV = 50;    // lower than this means the sensor is unplugged

DHT dht(DHT_PIN, DHT22);
AsyncWebServer server(80);

float temperature = NAN, humidity = NAN, gasIndex = NAN, baselineMv = 0;
uint32_t gasMv = 0;

uint32_t readGasMv() {
  uint32_t total = 0;
  for (int i = 0; i < 16; i++) total += analogReadMilliVolts(MQ135_PIN);
  return total / 16;
}

const char *airLabel() {
  if (isnan(gasIndex)) return millis() < WARMUP_MS ? "Warming up, about a minute" : "The gas sensor is not responding";
  if (gasIndex < 130) return "Clean";
  if (gasIndex < 200) return "Getting stuffy";
  return "Poor. Open a window";
}

void sampleSensors() {
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();
  gasMv = readGasMv();

  if (millis() < WARMUP_MS || gasMv < MIN_GAS_MV) {
    gasIndex = NAN;
    return;
  }
  // Remember the cleanest air seen, drifting up slowly so one odd low reading does not stick.
  if (baselineMv == 0 || gasMv < baselineMv) baselineMv = gasMv;
  else baselineMv += (gasMv - baselineMv) * 0.00005f;
  gasIndex = 100.0f * gasMv / baselineMv;
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.printf("Join Wi-Fi \"%s\" and open http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", PAGE);
  });
  server.on("/api/state", HTTP_GET, [](AsyncWebServerRequest *request) {
    JsonDocument doc;  // NaN is sent as null, which the page shows as "--"
    doc["temperature"] = temperature;
    doc["humidity"] = humidity;
    doc["gasMv"] = gasMv;
    doc["gasIndex"] = gasIndex;
    doc["label"] = airLabel();
    String body;
    serializeJson(doc, body);
    request->send(200, "application/json", body);
  });
  server.begin();
}

void loop() {
  static uint32_t lastSample = -SAMPLE_MS;
  if (millis() - lastSample >= SAMPLE_MS) {
    lastSample = millis();
    sampleSensors();
    Serial.printf("%.1f C, %.0f %%, gas %lu mV, index %.0f (%s)\n", temperature, humidity,
                  (unsigned long)gasMv, gasIndex, airLabel());
  }
  delay(10);
}
