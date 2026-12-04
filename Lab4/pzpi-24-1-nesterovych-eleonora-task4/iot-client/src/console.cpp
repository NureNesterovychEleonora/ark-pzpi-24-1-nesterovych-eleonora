#include "console.h"

#include <Arduino.h>
#include <WiFi.h>
#include <cstdlib>
#include "local_api.h"
#include "commands.h"
#include "indication.h"
#include "settings_store.h"

using namespace habicore;

namespace {

const size_t kMaxLineLength = 200;
const size_t kMaxCertLength = 3000;

std::string line;
bool isReadingCert = false;
std::string certBuffer;

void printSettings(const DeviceContext& device) {
  const DeviceSettings& s = device.settings;
  Serial.println("Налаштування:");
  Serial.printf("  ssid      %s\r\n", s.ssid.empty() ? "(не задано)" : s.ssid.c_str());
  Serial.printf("  pass      %s\r\n", s.password.empty() ? "(не задано)" : "********");
  Serial.printf("  server    %s\r\n", s.serverUrl.empty() ? "(не задано)" : s.serverUrl.c_str());
  Serial.printf("  key       %s\r\n", maskSecret(s.deviceKey).c_str());
  Serial.printf("  interval  %d с\r\n", s.intervalSec);
  if (s.caCert.empty()) {
    Serial.println("  cert      (не задано)");
  } else {
    Serial.printf("  cert      є, %u байт\r\n", static_cast<unsigned>(s.caCert.size()));
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("Wi-Fi: підключено, IP %s\r\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("Wi-Fi: не підключено");
  }
  if (localApiStarted()) {
    Serial.printf("Локальний HTTP-інтерфейс: http://%s/status (у симуляторі: http://localhost:8180/status)\r\n",
                  WiFi.localIP().toString().c_str());
  } else {
    Serial.println("Локальний HTTP-інтерфейс: запуститься після підключення до Wi-Fi");
  }
}

void printStatus(const DeviceContext& device) {
  const ResourceController& c = device.controller;
  Serial.println("Стан кімнати:");
  if (c.hasBooking()) {
    Serial.printf("  бронювання   %ld (активне)\r\n", c.activeBookingId());
  } else {
    Serial.println("  бронювання   немає активного");
  }
  if (c.hasLimits()) {
    const Limits& l = c.limits();
    Serial.printf("  вода         %.2f з %.1f\r\n", c.waterUsed(), l.waterLimit);
    Serial.printf("  світло       %.3f з %.1f\r\n", c.lightUsed(), l.lightLimit);
    Serial.printf("  температура  допустимо %.1f..%.1f °C\r\n", l.tempMin, l.tempMax);
  } else {
    Serial.println("  ліміти       ще не отримано від сервера");
  }
  if (device.hasReadings) {
    const Readings& r = device.lastReadings;
    Serial.printf("  датчики      вода %.1f %%, освітленість %.0f лк, температура %.1f °C\r\n",
                  r.waterLevel, r.illuminance, r.temperature);
  }
  Serial.printf("  стан         %s\r\n", roomStateName(c.state()));
  Serial.printf("  світло       %s, дозволено: %s\r\n",
                lightModeName(c.mode()), maskToString(c.allowedModes()).c_str());
  Indication indication = chooseIndication(c.state(), c.hasBooking(), device.isPhoneLinked());
  Serial.printf("  індикація    %s\r\n", indicationName(indication));

  if (device.lastReportMs == 0) {
    Serial.println("  сервер       відповідей ще не було");
  } else {
    Serial.printf("  сервер       остання відповідь %lu с тому\r\n", (millis() - device.lastReportMs) / 1000);
  }
  if (!device.lastError.empty()) {
    Serial.printf("  помилка      %s\r\n", device.lastError.c_str());
  }
  Serial.printf("  телефон      %s, остання команда світла: %s\r\n",
                device.isPhoneLinked() ? "на зв'язку" : "не надсилав команд", device.lastLightResult.c_str());
}

void handleSet(DeviceContext& device, const Command& command) {
  std::string error = applySetting(device.settings, command.arg, command.value);
  if (!error.empty()) {
    Serial.printf("Помилка: %s\r\n", error.c_str());
    return;
  }
  saveSettings(device.settings);
  Serial.printf("Параметр %s збережено\r\n", command.arg.c_str());

  if (command.arg == "ssid" || command.arg == "pass") {
    device.wifiChanged = true;
  }
}

void finishCert(DeviceContext& device) {
  isReadingCert = false;
  if (!isPemCertificate(certBuffer)) {
    Serial.println("Помилка: це не сертифікат у форматі PEM");
    return;
  }
  device.settings.caCert = certBuffer;
  saveSettings(device.settings);
  Serial.printf("Сертифікат сервера збережено (%u байт)\r\n", static_cast<unsigned>(certBuffer.size()));
}

// Рядки сертифіката збираються до рядка -----END CERTIFICATE-----
void handleCertLine(DeviceContext& device, const std::string& text) {
  if (text == "cancel") {
    isReadingCert = false;
    Serial.println("Введення сертифіката скасовано");
    return;
  }
  certBuffer += text + "\n";
  if (text.find("-----END CERTIFICATE-----") != std::string::npos) {
    finishCert(device);
  } else if (certBuffer.size() > kMaxCertLength) {
    isReadingCert = false;
    Serial.println("Помилка: сертифікат завеликий");
  }
}

void handleLine(DeviceContext& device, const std::string& text) {
  if (isReadingCert) {
    handleCertLine(device, text);
    return;
  }

  Command command = parseCommand(text);
  if (command.name.empty()) {
    return;
  }

  if (command.name == "help") {
    consolePrintHelp();
  } else if (command.name == "show") {
    printSettings(device);
  } else if (command.name == "status") {
    printStatus(device);
  } else if (command.name == "set") {
    handleSet(device, command);
  } else if (command.name == "cert") {
    isReadingCert = true;
    certBuffer = "";
    Serial.println("Вставте вміст файлу server.crt (або введіть cancel)");
  } else if (command.name == "send") {
    device.sendNow = true;
  } else if (command.name == "reboot") {
    Serial.println("Перезавантаження...");
    delay(200);
    ESP.restart();
  } else if (command.name == "factory-reset") {
    clearSettings();
    Serial.println("Заводські налаштування відновлено, перезавантаження...");
    delay(200);
    ESP.restart();
  } else {
    Serial.printf("Невідома команда \"%s\". Перелік команд: help\r\n", command.name.c_str());
  }
}

}  // namespace

void consolePrintHelp() {
  Serial.println("Команди:");
  Serial.println("  help                    перелік команд");
  Serial.println("  show                    налаштування і стан підключень");
  Serial.println("  status                  ліміти, витрата, стан кімнати, режим світла");
  Serial.println("  set ssid <назва>        мережа Wi-Fi");
  Serial.println("  set pass <пароль>       пароль Wi-Fi (без значення - відкрита мережа)");
  Serial.println("  set server <адреса>     адреса сервера, наприклад https://host.wokwi.internal:3000");
  Serial.println("  set key <ключ>          ключ пристрою кімнати");
  Serial.println("  set interval <секунди>  інтервал вимірювань (5-300)");
  Serial.println("  cert                    ввести сертифікат сервера (вміст server.crt)");
  Serial.println("  send                    надіслати вимірювання зараз");
  Serial.println("  reboot                  перезавантаження");
  Serial.println("  factory-reset           відновлення заводських налаштувань");
}

void consolePoll(DeviceContext& device) {
  while (Serial.available() > 0) {
    char c = static_cast<char>(Serial.read());

    // Кінець рядка - \n або \r (порожні рядки пропускаються)
    if (c == '\n' || c == '\r') {
      std::string text = trim(line);
      line.clear();
      if (!text.empty()) {
        handleLine(device, text);
      }
    } else if (line.size() < kMaxLineLength) {
      line += c;
    }
  }
}
