#pragma once

// Збереження налаштувань в енергонезалежній пам'яті ESP32 (NVS, бібліотека Preferences)

#include "device_settings.h"

void loadSettings(habicore::DeviceSettings& settings);
void saveSettings(const habicore::DeviceSettings& settings);

// Відновлення заводських налаштувань: видалення всіх збережених значень
// (після цього діють значення defaultSettings() і сертифікат із server_cert.h)
void clearSettings();
