// Модульні тести логіки IoT-клієнта (без плати ESP32).
// Запуск на комп'ютері: pio test -e native

#include <unity.h>

#include "commands.h"
#include "device_settings.h"
#include "indication.h"
#include "light_mode.h"
#include "light_request.h"
#include "resource_control.h"
#include "sensors.h"

using namespace habicore;

void setUp() {}
void tearDown() {}

// ---------- Допоміжні дані ----------

Limits makeLimits() {
  Limits limits;
  limits.waterLimit = 10;
  limits.lightLimit = 1;
  limits.tempMin = 18;
  limits.tempMax = 26;
  return limits;
}

ServerReport bookingReport(float waterUsed, float lightUsed) {
  ServerReport report = emptyReport();
  report.limits = makeLimits();
  report.activeBookingId = 7;
  report.waterUsed = waterUsed;
  report.lightUsed = lightUsed;
  report.state = RoomState::Normal;
  report.allowedModes = kAllModes;
  return report;
}

const unsigned long kMinute = 60UL * 1000UL;

// Датчик із заданими послідовностями значень (для перевірки фільтра)
class FakeSensor : public SensorSource {
 public:
  FakeSensor(const float* temps, int count) : temps_(temps), count_(count), index_(0) {}
  Readings read() {
    Readings r;
    r.waterLevel = 50;
    r.illuminance = 100;
    r.temperature = temps_[index_ % count_];
    index_++;
    return r;
  }
  int calls() const { return index_; }

 private:
  const float* temps_;
  int count_;
  int index_;
};

// ---------- Режими світла ----------

void test_light_mode_names_and_power() {
  LightMode mode = LightMode::Off;
  TEST_ASSERT_TRUE(parseLightMode("medium", mode));
  TEST_ASSERT_EQUAL(LightMode::Medium, mode);
  TEST_ASSERT_FALSE(parseLightMode("max", mode));
  TEST_ASSERT_EQUAL_STRING("high", lightModeName(LightMode::High));
  TEST_ASSERT_EQUAL(3, lightModePower(LightMode::High));
  TEST_ASSERT_EQUAL(0, lightModeBrightness(LightMode::Off));
}

void test_highest_allowed_and_mask_text() {
  ModeMask offLow = maskOf(LightMode::Off) | maskOf(LightMode::Low);
  TEST_ASSERT_EQUAL(LightMode::Low, highestAllowed(offLow));
  TEST_ASSERT_EQUAL(LightMode::High, highestAllowed(kAllModes));
  TEST_ASSERT_EQUAL(LightMode::Off, highestAllowed(0));
  TEST_ASSERT_EQUAL_STRING("off,low", maskToString(offLow).c_str());
}

// ---------- Перевірка лімітів ----------

void test_without_booking_only_off_allowed() {
  Evaluation e = evaluateLimits(makeLimits(), false, 0, 0, 22);
  TEST_ASSERT_EQUAL(kOnlyOff, e.allowedModes);
  TEST_ASSERT_EQUAL(RoomState::Normal, e.state);
}

void test_temperature_out_of_range_is_violation() {
  TEST_ASSERT_EQUAL(RoomState::Violation, evaluateLimits(makeLimits(), false, 0, 0, 30).state);
  TEST_ASSERT_EQUAL(RoomState::Violation, evaluateLimits(makeLimits(), true, 0, 0, 15).state);
}

void test_warning_limits_light_modes() {
  Evaluation e = evaluateLimits(makeLimits(), true, 0, 0.8f, 22);
  TEST_ASSERT_EQUAL(RoomState::Warning, e.state);
  TEST_ASSERT_EQUAL(maskOf(LightMode::Off) | maskOf(LightMode::Low), e.allowedModes);
}

void test_exhausted_light_limit_allows_only_off() {
  Evaluation atLimit = evaluateLimits(makeLimits(), true, 0, 1.0f, 22);
  TEST_ASSERT_EQUAL(kOnlyOff, atLimit.allowedModes);
  TEST_ASSERT_EQUAL(RoomState::Warning, atLimit.state);

  Evaluation over = evaluateLimits(makeLimits(), true, 11, 0, 22);
  TEST_ASSERT_EQUAL(RoomState::Violation, over.state);
  TEST_ASSERT_EQUAL(kAllModes, over.allowedModes);
}

// ---------- Контролер ресурсів ----------

void test_controller_without_server_keeps_light_off() {
  ResourceController controller;
  controller.onMeasurement(90, 22, 0);
  TEST_ASSERT_FALSE(controller.setMode(LightMode::Low, 0));
  TEST_ASSERT_EQUAL(LightMode::Off, controller.mode());
}

void test_controller_accepts_allowed_mode() {
  ResourceController controller;
  controller.applyServerReport(bookingReport(0, 0), 0);
  TEST_ASSERT_TRUE(controller.hasBooking());
  TEST_ASSERT_TRUE(controller.setMode(LightMode::High, 0));
  TEST_ASSERT_EQUAL(LightMode::High, controller.mode());
}

void test_server_report_lowers_forbidden_mode() {
  ResourceController controller;
  controller.applyServerReport(bookingReport(0, 0), 0);
  controller.setMode(LightMode::High, 0);

  ServerReport report = bookingReport(0, 0.85f);
  report.allowedModes = maskOf(LightMode::Off) | maskOf(LightMode::Low);
  controller.applyServerReport(report, kMinute);
  TEST_ASSERT_EQUAL(LightMode::Low, controller.mode());
  TEST_ASSERT_FALSE(controller.setMode(LightMode::Medium, kMinute));
}

void test_local_light_accounting_switches_light_off() {
  ResourceController controller;
  controller.applyServerReport(bookingReport(0, 0.5f), 0);
  controller.setMode(LightMode::High, 0);

  // high = 3 одиниці на годину: за 4 хвилини витрата 0.2, разом 0.7 - менше порогу 0.8
  controller.onMeasurement(90, 22, 4 * kMinute);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.7f, controller.lightUsed());
  TEST_ASSERT_EQUAL(LightMode::High, controller.mode());

  // Ще 5 хвилин без зв'язку з сервером: 0.95 - поріг попередження, дозволено лише off і low
  controller.onMeasurement(90, 22, 9 * kMinute);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.95f, controller.lightUsed());
  TEST_ASSERT_EQUAL(RoomState::Warning, controller.state());
  TEST_ASSERT_EQUAL(LightMode::Low, controller.mode());

  // Режим low ще 5 хвилин: понад 1.0 - ліміт перевищено, світло вимикається
  controller.onMeasurement(90, 22, 14 * kMinute);
  TEST_ASSERT_TRUE(controller.lightUsed() > 1.0f);
  TEST_ASSERT_EQUAL(RoomState::Violation, controller.state());
  TEST_ASSERT_EQUAL(LightMode::Off, controller.mode());
}

void test_long_gap_is_limited() {
  ResourceController controller;
  controller.applyServerReport(bookingReport(0, 0), 0);
  controller.setMode(LightMode::Low, 0);
  // Проміжок 60 хвилин враховується як 5 хвилин (kMaxGapMs)
  controller.onMeasurement(90, 22, 60 * kMinute);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.0f / 60.0f, controller.lightUsed());
}

void test_local_water_accounting_detects_violation() {
  ResourceController controller;
  controller.applyServerReport(bookingReport(8, 0), 0);
  controller.onMeasurement(90, 22, kMinute);
  controller.onMeasurement(91, 22, 2 * kMinute);   // поповнення не враховується
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 8.0f, controller.waterUsed());
  TEST_ASSERT_EQUAL(RoomState::Warning, controller.state());

  controller.onMeasurement(88, 22, 3 * kMinute);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 11.0f, controller.waterUsed());
  TEST_ASSERT_EQUAL(RoomState::Violation, controller.state());
}

void test_server_report_replaces_local_estimate() {
  ResourceController controller;
  controller.applyServerReport(bookingReport(0, 0), 0);
  controller.onMeasurement(90, 22, kMinute);
  controller.onMeasurement(85, 22, 2 * kMinute);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.0f, controller.waterUsed());

  controller.applyServerReport(bookingReport(4, 0), 2 * kMinute);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 4.0f, controller.waterUsed());
}

void test_booking_end_turns_light_off() {
  ResourceController controller;
  controller.applyServerReport(bookingReport(0, 0), 0);
  controller.setMode(LightMode::Medium, 0);

  ServerReport finished = emptyReport();
  finished.limits = makeLimits();
  controller.applyServerReport(finished, kMinute);
  TEST_ASSERT_FALSE(controller.hasBooking());
  TEST_ASSERT_EQUAL(LightMode::Off, controller.mode());
}

// ---------- Індикація ----------

void test_indication_priority() {
  TEST_ASSERT_EQUAL(Indication::Violation, chooseIndication(RoomState::Violation, true, false));
  TEST_ASSERT_EQUAL(Indication::WaitingPhone, chooseIndication(RoomState::Normal, true, false));
  TEST_ASSERT_EQUAL(Indication::Normal, chooseIndication(RoomState::Warning, true, true));
  TEST_ASSERT_EQUAL(Indication::Normal, chooseIndication(RoomState::Normal, false, false));
}

void test_indication_colors_and_blinking() {
  RgbLevel red = indicationLevel(Indication::Violation, 0);
  TEST_ASSERT_TRUE(red.red);
  TEST_ASSERT_FALSE(red.green);
  TEST_ASSERT_TRUE(indicationLevel(Indication::Normal, 0).green);
  TEST_ASSERT_TRUE(indicationLevel(Indication::WaitingPhone, 100).blue);
  TEST_ASSERT_FALSE(indicationLevel(Indication::WaitingPhone, 600).blue);
}

// ---------- Датчики ----------

void test_median() {
  float odd[] = {5, 1, 3};
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.0f, median(odd, 3));
  float even[] = {4, 1, 3, 2};
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.5f, median(even, 4));
}

void test_filter_removes_outlier() {
  const float temps[] = {22.0f, 22.2f, 35.0f, 21.9f, 22.1f};
  FakeSensor sensor(temps, 5);
  Readings r = readFiltered(sensor, 5);
  TEST_ASSERT_EQUAL(5, sensor.calls());
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 22.1f, r.temperature);
}

void test_adc_to_temperature() {
  // Середина шкали АЦП - опір NTC дорівнює опору дільника, тобто 25 °C
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 25.0f, adcToTemperature(2048));
  // Більша температура - менший опір NTC - менше значення АЦП
  TEST_ASSERT_TRUE(adcToTemperature(1000) > 40.0f);
  TEST_ASSERT_TRUE(adcToTemperature(3000) < 10.0f);
  // Крайні значення не призводять до ділення на нуль
  TEST_ASSERT_TRUE(adcToTemperature(0) > -100.0f);
  TEST_ASSERT_TRUE(adcToTemperature(4095) < 200.0f);
}

void test_adc_to_illuminance_and_water() {
  // 5/6 шкали - опір фоторезистора 50 кОм, що відповідає 10 лк
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 10.0f, adcToIlluminance(3413));
  TEST_ASSERT_TRUE(adcToIlluminance(500) > adcToIlluminance(2000));
  TEST_ASSERT_TRUE(adcToIlluminance(0) <= 100000.0f);

  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, adcToWaterLevel(0));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 100.0f, adcToWaterLevel(4095));
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 50.0f, adcToWaterLevel(2048));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 100.0f, adcToWaterLevel(5000));
}

// ---------- Налаштування ----------

void test_apply_settings() {
  DeviceSettings s = defaultSettings();
  TEST_ASSERT_EQUAL(10, s.intervalSec);
  TEST_ASSERT_EQUAL_STRING("Wokwi-GUEST", s.ssid.c_str());
  TEST_ASSERT_EQUAL_STRING("https://host.wokwi.internal:3000", s.serverUrl.c_str());
  TEST_ASSERT_EQUAL_STRING("demo-device-key-room-1", s.deviceKey.c_str());
  TEST_ASSERT_EQUAL_STRING("", applySetting(s, "ssid", "Home WiFi").c_str());
  TEST_ASSERT_EQUAL_STRING("", applySetting(s, "server", "https://192.168.0.105:3000/").c_str());
  TEST_ASSERT_EQUAL_STRING("https://192.168.0.105:3000", s.serverUrl.c_str());
  TEST_ASSERT_EQUAL_STRING("https://192.168.0.105:3000/api/measurements", measurementsUrl(s).c_str());
  TEST_ASSERT_EQUAL_STRING("", applySetting(s, "interval", "30").c_str());
  TEST_ASSERT_EQUAL(30, s.intervalSec);
}

void test_reject_invalid_settings() {
  DeviceSettings s = defaultSettings();
  TEST_ASSERT_TRUE(applySetting(s, "server", "http://192.168.0.105:3000").size() > 0);
  TEST_ASSERT_TRUE(applySetting(s, "interval", "2").size() > 0);
  TEST_ASSERT_TRUE(applySetting(s, "interval", "ten").size() > 0);
  TEST_ASSERT_TRUE(applySetting(s, "pass", "short").size() > 0);
  TEST_ASSERT_TRUE(applySetting(s, "key", "with space").size() > 0);
  TEST_ASSERT_TRUE(applySetting(s, "color", "red").size() > 0);
  TEST_ASSERT_EQUAL(10, s.intervalSec);
  TEST_ASSERT_EQUAL_STRING("", applySetting(s, "pass", "").c_str());
}

void test_ready_for_server() {
  DeviceSettings s = defaultSettings();
  std::string missing;
  s.ssid = "";
  TEST_ASSERT_FALSE(isReadyForServer(s, missing));
  TEST_ASSERT_EQUAL_STRING("мережа Wi-Fi (set ssid)", missing.c_str());
  applySetting(s, "ssid", "Wokwi-GUEST");
  TEST_ASSERT_FALSE(isReadyForServer(s, missing));
  TEST_ASSERT_EQUAL_STRING("сертифікат сервера (cert)", missing.c_str());
  s.caCert = "-----BEGIN CERTIFICATE-----\nAAA\n-----END CERTIFICATE-----\n";
  TEST_ASSERT_TRUE(isPemCertificate(s.caCert));
  TEST_ASSERT_TRUE(isReadyForServer(s, missing));
  TEST_ASSERT_EQUAL_STRING("demo****", maskSecret(s.deviceKey).c_str());
}

// ---------- Команди ----------

void test_parse_console_command() {
  Command c = parseCommand("  set ssid My Home WiFi \r\n");
  TEST_ASSERT_EQUAL_STRING("set", c.name.c_str());
  TEST_ASSERT_EQUAL_STRING("ssid", c.arg.c_str());
  TEST_ASSERT_EQUAL_STRING("My Home WiFi", c.value.c_str());

  Command single = parseCommand("reboot");
  TEST_ASSERT_EQUAL_STRING("reboot", single.name.c_str());
  TEST_ASSERT_EQUAL_STRING("", single.arg.c_str());
}

// ---------- Команда світла з телефона ----------

void test_light_request_accepted() {
  LightMode mode = LightMode::Off;
  LightResult r = checkLightRequest("ebec802b31dfcad8", "medium", 5, "ebec802b31dfcad8", kAllModes, mode);
  TEST_ASSERT_EQUAL(LightResult::Ok, r);
  TEST_ASSERT_EQUAL(LightMode::Medium, mode);
  TEST_ASSERT_EQUAL_STRING("ok", lightResultName(r));
  TEST_ASSERT_EQUAL(200, lightResultHttpStatus(r));
}

void test_light_request_rejected() {
  LightMode mode = LightMode::Off;
  ModeMask offLow = maskOf(LightMode::Off) | maskOf(LightMode::Low);
  TEST_ASSERT_EQUAL(LightResult::BadRequest, checkLightRequest("abc", "max", 5, "abc", kAllModes, mode));
  TEST_ASSERT_EQUAL(LightResult::BadRequest, checkLightRequest("", "low", 5, "abc", kAllModes, mode));
  TEST_ASSERT_EQUAL(LightResult::NoBooking, checkLightRequest("abc", "low", 0, "abc", kAllModes, mode));
  TEST_ASSERT_EQUAL(LightResult::BadToken, checkLightRequest("xyz", "low", 5, "abc", kAllModes, mode));
  TEST_ASSERT_EQUAL(LightResult::NotAllowed, checkLightRequest("abc", "high", 5, "abc", offLow, mode));
  TEST_ASSERT_EQUAL(403, lightResultHttpStatus(LightResult::BadToken));
  TEST_ASSERT_EQUAL_STRING("not-allowed", lightResultName(LightResult::NotAllowed));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_light_mode_names_and_power);
  RUN_TEST(test_highest_allowed_and_mask_text);
  RUN_TEST(test_without_booking_only_off_allowed);
  RUN_TEST(test_temperature_out_of_range_is_violation);
  RUN_TEST(test_warning_limits_light_modes);
  RUN_TEST(test_exhausted_light_limit_allows_only_off);
  RUN_TEST(test_controller_without_server_keeps_light_off);
  RUN_TEST(test_controller_accepts_allowed_mode);
  RUN_TEST(test_server_report_lowers_forbidden_mode);
  RUN_TEST(test_local_light_accounting_switches_light_off);
  RUN_TEST(test_long_gap_is_limited);
  RUN_TEST(test_local_water_accounting_detects_violation);
  RUN_TEST(test_server_report_replaces_local_estimate);
  RUN_TEST(test_booking_end_turns_light_off);
  RUN_TEST(test_indication_priority);
  RUN_TEST(test_indication_colors_and_blinking);
  RUN_TEST(test_median);
  RUN_TEST(test_filter_removes_outlier);
  RUN_TEST(test_adc_to_temperature);
  RUN_TEST(test_adc_to_illuminance_and_water);
  RUN_TEST(test_apply_settings);
  RUN_TEST(test_reject_invalid_settings);
  RUN_TEST(test_ready_for_server);
  RUN_TEST(test_parse_console_command);
  RUN_TEST(test_light_request_accepted);
  RUN_TEST(test_light_request_rejected);
  return UNITY_END();
}
