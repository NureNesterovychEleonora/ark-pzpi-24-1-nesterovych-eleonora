#include "device_settings.h"

#include <cstdlib>

namespace habicore {

namespace {

const int kDefaultIntervalSec = 10;
const char kDefaultSsid[] = "Wokwi-GUEST";                         // відкрита мережа симулятора
const char kDefaultServerUrl[] = "https://host.wokwi.internal:3000";  // комп'ютер, на якому працює симулятор
const char kDefaultDeviceKey[] = "demo-device-key-room-1";
const size_t kMaxSsidLength = 32;
const size_t kMinPasswordLength = 8;
const size_t kMaxPasswordLength = 63;
const size_t kMaxUrlLength = 120;
const size_t kMaxKeyLength = 64;
const char kHttpsPrefix[] = "https://";

bool startsWith(const std::string& text, const std::string& prefix) {
  return text.compare(0, prefix.size(), prefix) == 0;
}

bool parseInt(const std::string& text, int& value) {
  if (text.empty() || text.size() > 6) {
    return false;
  }
  for (size_t i = 0; i < text.size(); i++) {
    if (text[i] < '0' || text[i] > '9') {
      return false;
    }
  }
  value = std::atoi(text.c_str());
  return true;
}

}  // namespace

DeviceSettings defaultSettings() {
  DeviceSettings settings;
  settings.ssid = kDefaultSsid;
  settings.serverUrl = kDefaultServerUrl;
  settings.deviceKey = kDefaultDeviceKey;
  settings.intervalSec = kDefaultIntervalSec;
  return settings;
}

std::string applySetting(DeviceSettings& settings, const std::string& key, const std::string& value) {
  if (key == "ssid") {
    if (value.empty() || value.size() > kMaxSsidLength) {
      return "назва мережі має містити від 1 до 32 символів";
    }
    settings.ssid = value;
  } else if (key == "pass") {
    bool isOpenNetwork = value.empty();
    if (!isOpenNetwork && (value.size() < kMinPasswordLength || value.size() > kMaxPasswordLength)) {
      return "пароль має містити від 8 до 63 символів (або бути порожнім для відкритої мережі)";
    }
    settings.password = value;
  } else if (key == "server") {
    std::string url = value;
    while (!url.empty() && url[url.size() - 1] == '/') {
      url.erase(url.size() - 1);
    }
    if (!startsWith(url, kHttpsPrefix) || url.size() <= sizeof(kHttpsPrefix) - 1 || url.size() > kMaxUrlLength) {
      return "адреса має починатися з https://, наприклад https://host.wokwi.internal:3000";
    }
    settings.serverUrl = url;
  } else if (key == "key") {
    if (value.empty() || value.size() > kMaxKeyLength || value.find(' ') != std::string::npos) {
      return "ключ пристрою має містити від 1 до 64 символів без пробілів";
    }
    settings.deviceKey = value;
  } else if (key == "interval") {
    int seconds = 0;
    if (!parseInt(value, seconds) || seconds < kMinIntervalSec || seconds > kMaxIntervalSec) {
      return "інтервал має бути цілим числом від 5 до 300 секунд";
    }
    settings.intervalSec = seconds;
  } else {
    return "невідомий параметр (ssid, pass, server, key, interval)";
  }
  return "";
}

bool isReadyForServer(const DeviceSettings& settings, std::string& missing) {
  if (settings.ssid.empty()) {
    missing = "мережа Wi-Fi (set ssid)";
  } else if (settings.serverUrl.empty()) {
    missing = "адреса сервера (set server)";
  } else if (settings.deviceKey.empty()) {
    missing = "ключ пристрою (set key)";
  } else if (settings.caCert.empty()) {
    missing = "сертифікат сервера (cert)";
  } else {
    missing = "";
    return true;
  }
  return false;
}

std::string measurementsUrl(const DeviceSettings& settings) {
  return settings.serverUrl + "/api/measurements";
}

bool isPemCertificate(const std::string& text) {
  return text.find("-----BEGIN CERTIFICATE-----") != std::string::npos
      && text.find("-----END CERTIFICATE-----") != std::string::npos;
}

std::string maskSecret(const std::string& value) {
  if (value.empty()) {
    return "(не задано)";
  }
  if (value.size() <= 4) {
    return "****";
  }
  return value.substr(0, 4) + "****";
}

}  // namespace habicore
