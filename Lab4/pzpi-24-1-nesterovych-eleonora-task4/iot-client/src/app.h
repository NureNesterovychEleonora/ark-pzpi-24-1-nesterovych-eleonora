#pragma once

// Спільний стан IoT-клієнта, з яким працюють головний цикл і консоль

#include <string>
#include "device_settings.h"
#include "resource_control.h"
#include "sensors.h"

struct DeviceContext {
  habicore::DeviceSettings settings;
  habicore::ResourceController controller;

  habicore::Readings lastReadings = {0, 0, 0};  // останнє вимірювання після фільтра
  bool hasReadings = false;

  bool sendNow = false;       // надіслати вимірювання, не чекаючи інтервалу
  bool wifiChanged = false;   // параметри Wi-Fi змінено - потрібне перепідключення

  int lastHttpCode = 0;            // код останньої відповіді сервера
  std::string lastError;           // помилка останнього обміну із сервером
  unsigned long lastReportMs = 0;  // час останньої успішної відповіді (millis)
  std::string lastLightResult = "-";  // результат останньої команди світла з телефона
  long phoneBookingId = 0;            // бронювання, для якого телефон надіслав правильний токен

  // Телефон мешканця на зв'язку: надіслав команду з правильним токеном для поточного бронювання
  bool isPhoneLinked() const {
    return controller.hasBooking() && phoneBookingId == controller.activeBookingId();
  }
};
