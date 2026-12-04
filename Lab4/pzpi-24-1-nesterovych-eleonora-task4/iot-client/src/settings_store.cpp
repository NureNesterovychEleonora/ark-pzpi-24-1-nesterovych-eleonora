#include "settings_store.h"

#include <Preferences.h>
#include "server_cert.h"

namespace {

const char kNamespace[] = "habicore";

// Значення з пам'яті; якщо його ще не збережено - значення за замовчуванням
// (перевірка isKey потрібна, щоб бібліотека не виводила повідомлення про відсутній ключ)
std::string readString(Preferences& prefs, const char* key, const std::string& fallback) {
  if (!prefs.isKey(key)) {
    return fallback;
  }
  return std::string(prefs.getString(key, fallback.c_str()).c_str());
}

}  // namespace

void loadSettings(habicore::DeviceSettings& settings) {
  habicore::DeviceSettings defaults = habicore::defaultSettings();
  defaults.caCert = kDefaultServerCert;

  Preferences prefs;
  prefs.begin(kNamespace, false);
  settings.ssid = readString(prefs, "ssid", defaults.ssid);
  settings.password = readString(prefs, "pass", defaults.password);
  settings.serverUrl = readString(prefs, "server", defaults.serverUrl);
  settings.deviceKey = readString(prefs, "key", defaults.deviceKey);
  settings.caCert = readString(prefs, "cert", defaults.caCert);
  settings.intervalSec = prefs.getInt("interval", defaults.intervalSec);
  prefs.end();
}

void saveSettings(const habicore::DeviceSettings& settings) {
  Preferences prefs;
  prefs.begin(kNamespace, false);
  prefs.putString("ssid", settings.ssid.c_str());
  prefs.putString("pass", settings.password.c_str());
  prefs.putString("server", settings.serverUrl.c_str());
  prefs.putString("key", settings.deviceKey.c_str());
  prefs.putString("cert", settings.caCert.c_str());
  prefs.putInt("interval", settings.intervalSec);
  prefs.end();
}

void clearSettings() {
  Preferences prefs;
  prefs.begin(kNamespace, false);
  prefs.clear();
  prefs.end();
}
