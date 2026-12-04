#include "server_client.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

using namespace habicore;

namespace {

const int kConnectTimeoutMs = 10000;   // із запасом: TLS у симуляторі працює повільніше
const int kResponseTimeoutMs = 15000;
const int kHttpCreated = 201;
const size_t kMaxErrorText = 120;

// Розбір відповіді сервера:
// { limits: {...}, activeBookingId, usage: { water: { used }, light: { used } },
//   state, allowedLightModes: [...], violations: [{ resource, ... }] }
bool parseReport(const String& body, ServerReport& report, std::string& violations) {
  JsonDocument doc;
  if (deserializeJson(doc, body)) {
    return false;
  }

  JsonObjectConst limits = doc["limits"];
  if (limits.isNull()) {
    return false;
  }

  report = emptyReport();
  report.limits.waterLimit = limits["waterLimit"] | 0.0f;
  report.limits.lightLimit = limits["lightLimit"] | 0.0f;
  report.limits.tempMin = limits["tempMin"] | 0.0f;
  report.limits.tempMax = limits["tempMax"] | 0.0f;

  // null (немає активного бронювання) перетворюється на 0
  report.activeBookingId = doc["activeBookingId"] | 0L;
  report.waterUsed = doc["usage"]["water"]["used"] | 0.0f;
  report.lightUsed = doc["usage"]["light"]["used"] | 0.0f;

  RoomState state;
  if (parseRoomState(doc["state"] | "normal", state)) {
    report.state = state;
  }

  report.allowedModes = 0;
  for (JsonVariantConst item : doc["allowedLightModes"].as<JsonArrayConst>()) {
    LightMode mode;
    if (parseLightMode(item | "", mode)) {
      report.allowedModes |= maskOf(mode);
    }
  }
  if (report.allowedModes == 0) {
    report.allowedModes = kOnlyOff;
  }

  violations = "";
  for (JsonVariantConst item : doc["violations"].as<JsonArrayConst>()) {
    if (!violations.empty()) {
      violations += ", ";
    }
    violations += item["resource"] | "?";
  }
  return true;
}

std::string buildBody(const Readings& r, LightMode lightMode) {
  char body[160];
  snprintf(body, sizeof(body),
           "{\"waterLevel\":%.2f,\"illuminance\":%.1f,\"temperature\":%.2f,\"lightMode\":\"%s\"}",
           r.waterLevel, r.illuminance, r.temperature, lightModeName(lightMode));
  return body;
}

}  // namespace

SendOutcome sendMeasurement(const DeviceSettings& settings, const Readings& readings, LightMode lightMode) {
  SendOutcome outcome;
  outcome.ok = false;
  outcome.httpCode = 0;
  outcome.report = emptyReport();

  if (WiFi.status() != WL_CONNECTED) {
    outcome.error = "немає з'єднання Wi-Fi";
    return outcome;
  }

  // Сервер перевіряється за його сертифікатом, збереженим у пам'яті пристрою
  WiFiClientSecure client;
  client.setCACert(settings.caCert.c_str());

  HTTPClient http;
  if (!http.begin(client, measurementsUrl(settings).c_str())) {
    outcome.error = "некоректна адреса сервера";
    return outcome;
  }
  http.setConnectTimeout(kConnectTimeoutMs);
  http.setTimeout(kResponseTimeoutMs);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Device-Key", settings.deviceKey.c_str());

  outcome.httpCode = http.POST(String(buildBody(readings, lightMode).c_str()));

  if (outcome.httpCode <= 0) {
    outcome.error = http.errorToString(outcome.httpCode).c_str();
    // Причина помилки TLS (наприклад, сертифікат не відповідає серверу)
    char tlsError[100];
    if (client.lastError(tlsError, sizeof(tlsError)) != 0) {
      outcome.error += std::string("; TLS: ") + tlsError;
    }
    http.end();
    return outcome;
  }

  String response = http.getString();
  http.end();

  if (outcome.httpCode != kHttpCreated) {
    outcome.error = "HTTP " + std::to_string(outcome.httpCode) + ": "
        + std::string(response.c_str()).substr(0, kMaxErrorText);
    return outcome;
  }
  if (!parseReport(response, outcome.report, outcome.violations)) {
    outcome.error = "некоректна відповідь сервера";
    return outcome;
  }

  outcome.ok = true;
  return outcome;
}
