#include "resource_control.h"

namespace habicore {

namespace {

const char* const kStateNames[] = {"normal", "warning", "violation"};
const float kMsInHour = 3600.0f * 1000.0f;

// Частка використаного ліміту (1 = використано весь ліміт), як на сервері
float usageRatio(float used, float limit) {
  if (limit <= 0) {
    return used > 0 ? 1000.0f : 0.0f;
  }
  return used / limit;
}

}  // namespace

const char* roomStateName(RoomState state) {
  return kStateNames[static_cast<uint8_t>(state)];
}

bool parseRoomState(const std::string& text, RoomState& state) {
  for (uint8_t i = 0; i < 3; i++) {
    if (text == kStateNames[i]) {
      state = static_cast<RoomState>(i);
      return true;
    }
  }
  return false;
}

ServerReport emptyReport() {
  ServerReport report;
  report.limits.waterLimit = 0;
  report.limits.lightLimit = 0;
  report.limits.tempMin = 0;
  report.limits.tempMax = 0;
  report.activeBookingId = 0;
  report.waterUsed = 0;
  report.lightUsed = 0;
  report.state = RoomState::Normal;
  report.allowedModes = kOnlyOff;
  return report;
}

Evaluation evaluateLimits(const Limits& limits, bool hasBooking,
                          float waterUsed, float lightUsed, float temperature) {
  Evaluation result;
  bool isTempOut = temperature < limits.tempMin || temperature > limits.tempMax;

  // Без активного бронювання світло вимкнене, перевіряється лише температура
  if (!hasBooking) {
    result.state = isTempOut ? RoomState::Violation : RoomState::Normal;
    result.allowedModes = kOnlyOff;
    return result;
  }

  float waterRatio = usageRatio(waterUsed, limits.waterLimit);
  float lightRatio = usageRatio(lightUsed, limits.lightLimit);

  // Дозволені режими світла залежать від залишку ліміту світла
  if (lightRatio >= 1.0f) {
    result.allowedModes = kOnlyOff;
  } else if (lightRatio >= kWarningRatio) {
    result.allowedModes = maskOf(LightMode::Off) | maskOf(LightMode::Low);
  } else {
    result.allowedModes = kAllModes;
  }

  if (isTempOut || waterRatio > 1.0f || lightRatio > 1.0f) {
    result.state = RoomState::Violation;
  } else if (waterRatio >= kWarningRatio || lightRatio >= kWarningRatio) {
    result.state = RoomState::Warning;
  } else {
    result.state = RoomState::Normal;
  }
  return result;
}

ResourceController::ResourceController()
    : limits_(emptyReport().limits),
      hasLimits_(false),
      bookingId_(0),
      serverWater_(0),
      serverLight_(0),
      localWater_(0),
      localLight_(0),
      hasLastLevel_(false),
      lastLevel_(0),
      lastTemperature_(0),
      lastLightMs_(0),
      state_(RoomState::Normal),
      serverAllowed_(kOnlyOff),
      allowed_(kOnlyOff),
      mode_(LightMode::Off) {}

void ResourceController::applyServerReport(const ServerReport& report, unsigned long nowMs) {
  limits_ = report.limits;
  hasLimits_ = true;
  bookingId_ = report.activeBookingId;

  // Сервер уже врахував усі надіслані вимірювання, локальна оцінка починається заново
  serverWater_ = report.waterUsed;
  serverLight_ = report.lightUsed;
  localWater_ = 0;
  localLight_ = 0;
  lastLightMs_ = nowMs;

  state_ = report.state;
  serverAllowed_ = report.allowedModes;

  Evaluation local = evaluateLimits(limits_, hasBooking(), waterUsed(), lightUsed(), lastTemperature_);
  allowed_ = serverAllowed_ & local.allowedModes;
  enforceMode();
}

void ResourceController::onMeasurement(float waterLevel, float temperature, unsigned long nowMs) {
  accountLight(nowMs);

  // Витрата води - зменшення рівня в ємності, поповнення не враховується
  if (hasBooking() && hasLastLevel_ && waterLevel < lastLevel_) {
    localWater_ += lastLevel_ - waterLevel;
  }
  lastLevel_ = waterLevel;
  hasLastLevel_ = true;
  lastTemperature_ = temperature;

  // Поки сервер не надіслав ліміти, світло вмикати не можна
  if (!hasLimits_) {
    state_ = RoomState::Normal;
    allowed_ = kOnlyOff;
    enforceMode();
    return;
  }

  Evaluation local = evaluateLimits(limits_, hasBooking(), waterUsed(), lightUsed(), temperature);
  state_ = local.state;
  allowed_ = serverAllowed_ & local.allowedModes;
  enforceMode();
}

bool ResourceController::setMode(LightMode mode, unsigned long nowMs) {
  if (!(allowed_ & maskOf(mode))) {
    return false;
  }
  // Час роботи попереднього режиму враховується до зміни
  accountLight(nowMs);
  mode_ = mode;
  return true;
}

// Витрата світла - потужність режиму, помножена на час його роботи
void ResourceController::accountLight(unsigned long nowMs) {
  unsigned long elapsed = nowMs - lastLightMs_;
  if (elapsed > kMaxGapMs) {
    elapsed = kMaxGapMs;
  }
  if (hasBooking()) {
    localLight_ += lightModePower(mode_) * (elapsed / kMsInHour);
  }
  lastLightMs_ = nowMs;
}

// Якщо поточний режим став забороненим, вмикається найяскравіший дозволений
void ResourceController::enforceMode() {
  if (!(allowed_ & maskOf(mode_))) {
    mode_ = highestAllowed(allowed_);
  }
}

}  // namespace habicore
