#pragma once

// Локальний контроль ресурсів кімнати.
// Пристрій отримує від сервера ліміти, витрату активного бронювання, стан і дозволені
// режими світла. Між відповідями сервера (і без зв'язку з ним) витрата оцінюється
// локально, а ліміти перевіряються за тими самими правилами, що й на сервері.

#include <string>
#include "light_mode.h"

namespace habicore {

enum class RoomState : uint8_t { Normal = 0, Warning = 1, Violation = 2 };

const char* roomStateName(RoomState state);
bool parseRoomState(const std::string& text, RoomState& state);

// Поріг попередження (параметр сервера limitWarningRatio)
const float kWarningRatio = 0.8f;

// Найбільший проміжок між вимірюваннями, що враховується (параметр maxMeasurementGapSeconds)
const unsigned long kMaxGapMs = 300UL * 1000UL;

struct Limits {
  float waterLimit;
  float lightLimit;
  float tempMin;
  float tempMax;
};

// Дані з відповіді сервера на надіслане вимірювання
struct ServerReport {
  Limits limits;
  long activeBookingId;   // 0 - активного бронювання немає
  float waterUsed;        // витрата бронювання
  float lightUsed;
  RoomState state;
  ModeMask allowedModes;
};

ServerReport emptyReport();

// Результат локальної перевірки лімітів
struct Evaluation {
  RoomState state;
  ModeMask allowedModes;
};

// Перевірка лімітів. hasBooking = false: світло вмикати не можна, контролюється лише температура.
Evaluation evaluateLimits(const Limits& limits, bool hasBooking,
                          float waterUsed, float lightUsed, float temperature);

class ResourceController {
 public:
  ResourceController();

  // Відповідь сервера замінює локальну оцінку витрати
  void applyServerReport(const ServerReport& report, unsigned long nowMs);

  // Нове вимірювання: облік витрати і перевірка лімітів без звернення до сервера
  void onMeasurement(float waterLevel, float temperature, unsigned long nowMs);

  // Зміна режиму світла. Повертає false, якщо режим зараз заборонено.
  bool setMode(LightMode mode, unsigned long nowMs);

  LightMode mode() const { return mode_; }
  RoomState state() const { return state_; }
  ModeMask allowedModes() const { return allowed_; }
  long activeBookingId() const { return bookingId_; }
  bool hasBooking() const { return bookingId_ != 0; }
  bool hasLimits() const { return hasLimits_; }
  const Limits& limits() const { return limits_; }
  float waterUsed() const { return serverWater_ + localWater_; }
  float lightUsed() const { return serverLight_ + localLight_; }

 private:
  void accountLight(unsigned long nowMs);
  void enforceMode();

  Limits limits_;
  bool hasLimits_;
  long bookingId_;
  float serverWater_;
  float serverLight_;
  float localWater_;
  float localLight_;
  bool hasLastLevel_;
  float lastLevel_;
  float lastTemperature_;
  unsigned long lastLightMs_;
  RoomState state_;
  ModeMask serverAllowed_;
  ModeMask allowed_;
  LightMode mode_;
};

}  // namespace habicore
