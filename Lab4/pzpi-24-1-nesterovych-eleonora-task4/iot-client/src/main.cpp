// HabiCore IoT-клієнт для ESP32 (виконується в симуляторі Wokwi): пристрій кімнати
// навчального житлового модуля. Зчитує датчики рівня води, освітленості й температури,
// надсилає вимірювання на сервер через HTTPS, локально контролює ліміти й режими світла,
// приймає команди світла з телефона через локальний HTTP-інтерфейс і показує стан RGB-світлодіодом.

#include <Arduino.h>
#include <WiFi.h>

#include "analog_sensors.h"
#include "app.h"
#include "console.h"
#include "indication.h"
#include "local_api.h"
#include "outputs.h"
#include "server_client.h"
#include "settings_store.h"

using namespace habicore;

namespace {

const char kFirmwareVersion[] = "1.0";
const int kFilterSamples = 5;  // кількість зчитувань для медіанного фільтра
const char kNtpServer[] = "pool.ntp.org";

DeviceContext device;
AnalogSensors sensors;

unsigned long lastMeasurementMs = 0;
bool wasWifiConnected = false;
bool wasPhoneLinked = false;
LightMode appliedMode = LightMode::Off;
Indication shownIndication = Indication::Normal;

// ---------- Wi-Fi ----------

void startWifi() {
  WiFi.disconnect();
  if (device.settings.ssid.empty()) {
    Serial.println("Wi-Fi не налаштовано: set ssid <назва>, set pass <пароль>");
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  const char* password = device.settings.password.empty() ? nullptr : device.settings.password.c_str();
  WiFi.begin(device.settings.ssid.c_str(), password);
  Serial.printf("Підключення до Wi-Fi \"%s\"...\r\n", device.settings.ssid.c_str());
}

void watchWifi() {
  if (device.wifiChanged) {
    device.wifiChanged = false;
    startWifi();
  }

  bool isConnected = WiFi.status() == WL_CONNECTED;
  if (isConnected == wasWifiConnected) {
    return;
  }
  wasWifiConnected = isConnected;
  if (isConnected) {
    Serial.printf("Wi-Fi підключено, IP %s\r\n", WiFi.localIP().toString().c_str());
    // Точний час потрібен для перевірки строку дії сертифіката сервера
    configTime(0, 0, kNtpServer);
    if (!localApiStarted()) {
      localApiBegin(device);
      Serial.printf("Локальний HTTP-інтерфейс для телефона: http://%s/status (порт %d)\r\n",
                    WiFi.localIP().toString().c_str(), kLocalApiPort);
    }
    device.sendNow = true;
  } else {
    Serial.println("Wi-Fi з'єднання втрачено, локальний контроль ресурсів продовжує роботу");
  }
}

// ---------- Вимірювання та обмін із сервером ----------

void printReport(const SendOutcome& outcome) {
  const ResourceController& c = device.controller;
  Serial.printf("  сервер: стан %s, бронювання %s, дозволено %s\r\n",
                roomStateName(c.state()),
                c.hasBooking() ? std::to_string(c.activeBookingId()).c_str() : "немає",
                maskToString(c.allowedModes()).c_str());
  if (c.hasBooking()) {
    Serial.printf("  витрата: вода %.2f з %.1f, світло %.3f з %.1f\r\n",
                  c.waterUsed(), c.limits().waterLimit, c.lightUsed(), c.limits().lightLimit);
  }
  if (!outcome.violations.empty()) {
    Serial.printf("  нові перевищення: %s\r\n", outcome.violations.c_str());
  }
}

void measureAndSend() {
  // Зчитування датчиків з медіанним фільтром
  Readings readings = readFiltered(sensors, kFilterSamples);
  device.lastReadings = readings;
  device.hasReadings = true;

  // Локальна перевірка лімітів працює і без зв'язку із сервером
  device.controller.onMeasurement(readings.waterLevel, readings.temperature, millis());
  Serial.printf("[вимірювання] вода %.1f %%, освітленість %.0f лк, температура %.1f °C, світло %s\r\n",
                readings.waterLevel, readings.illuminance, readings.temperature,
                lightModeName(device.controller.mode()));

  std::string missing;
  if (!isReadyForServer(device.settings, missing)) {
    Serial.printf("  не надіслано: не задано %s\r\n", missing.c_str());
    return;
  }

  SendOutcome outcome = sendMeasurement(device.settings, readings, device.controller.mode());
  device.lastHttpCode = outcome.httpCode;
  if (!outcome.ok) {
    device.lastError = outcome.error;
    Serial.printf("  сервер недоступний (%s), працює локальний контроль\r\n", outcome.error.c_str());
    return;
  }

  device.controller.applyServerReport(outcome.report, millis());
  device.lastReportMs = millis();
  device.lastError = "";
  printReport(outcome);
}

// ---------- Світлодіоди ----------

void updateOutputs(unsigned long now) {
  const ResourceController& c = device.controller;

  if (c.mode() != appliedMode) {
    Serial.printf("[світло] %s -> %s\r\n", lightModeName(appliedMode), lightModeName(c.mode()));
    appliedMode = c.mode();
    setRoomLight(appliedMode);
  }

  bool isPhoneLinked = device.isPhoneLinked();
  if (isPhoneLinked != wasPhoneLinked) {
    wasPhoneLinked = isPhoneLinked;
    Serial.println(isPhoneLinked ? "[телефон] мешканець на зв'язку" : "[телефон] очікування команди мешканця");
  }

  Indication indication = chooseIndication(c.state(), c.hasBooking(), isPhoneLinked);
  if (indication != shownIndication) {
    shownIndication = indication;
    Serial.printf("[індикація] %s\r\n", indicationName(indication));
  }
  showIndication(indicationLevel(indication, now));
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("\r\nHabiCore IoT-клієнт, версія %s\r\n", kFirmwareVersion);

  outputsBegin();
  sensors.begin();
  loadSettings(device.settings);

  startWifi();
  Serial.println("Перелік команд консолі: help");
}

void loop() {
  consolePoll(device);
  watchWifi();
  localApiHandle();

  unsigned long now = millis();
  unsigned long intervalMs = static_cast<unsigned long>(device.settings.intervalSec) * 1000UL;
  if (device.sendNow || now - lastMeasurementMs >= intervalMs) {
    device.sendNow = false;
    lastMeasurementMs = now;
    measureAndSend();
  }

  updateOutputs(millis());
  delay(20);
}
