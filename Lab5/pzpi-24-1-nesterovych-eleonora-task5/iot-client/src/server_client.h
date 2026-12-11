#pragma once

// Обмін даними із серверною частиною: надсилання вимірювання запитом
// POST /api/measurements через HTTPS і розбір відповіді сервера

#include <string>
#include "device_settings.h"
#include "light_mode.h"
#include "resource_control.h"
#include "sensors.h"

struct SendOutcome {
  bool ok;
  int httpCode;               // код HTTP або від'ємний код помилки з'єднання
  std::string error;
  habicore::ServerReport report;
  std::string violations;     // ресурси нових перевищень через кому
};

SendOutcome sendMeasurement(const habicore::DeviceSettings& settings,
                            const habicore::Readings& readings,
                            habicore::LightMode lightMode);
