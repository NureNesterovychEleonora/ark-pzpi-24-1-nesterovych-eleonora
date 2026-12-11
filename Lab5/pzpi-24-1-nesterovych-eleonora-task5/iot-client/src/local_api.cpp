#include "local_api.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include "light_request.h"
#include "light_token.h"

using namespace habicore;

namespace {

WebServer server(kLocalApiPort);
DeviceContext* device = nullptr;
bool isStarted = false;

void addStatus(JsonDocument& doc) {
  const ResourceController& c = device->controller;
  doc["state"] = roomStateName(c.state());
  doc["mode"] = lightModeName(c.mode());

  JsonArray allowed = doc["allowedModes"].to<JsonArray>();
  for (int i = 0; i < kLightModeCount; i++) {
    LightMode mode = static_cast<LightMode>(i);
    if (c.allowedModes() & maskOf(mode)) {
      allowed.add(lightModeName(mode));
    }
  }

  if (c.hasBooking()) {
    doc["bookingId"] = c.activeBookingId();
  } else {
    doc["bookingId"] = nullptr;
  }
}

void sendJson(int status, const JsonDocument& doc) {
  String body;
  serializeJson(doc, body);
  server.send(status, "application/json", body);
}

void handleStatus() {
  JsonDocument doc;
  addStatus(doc);
  sendJson(200, doc);
}

void handleLight() {
  std::string token;
  std::string modeText;
  JsonDocument request;
  if (!deserializeJson(request, server.arg("plain"))) {
    token = request["token"] | "";
    modeText = request["mode"] | "";
  }

  // Очікуваний токен пристрій обчислює сам - так само, як сервер під час поселення
  const ResourceController& c = device->controller;
  std::string expected;
  if (c.hasBooking()) {
    expected = lightSessionToken(device->settings.deviceKey, c.activeBookingId());
  }

  LightMode mode = LightMode::Off;
  LightResult result = checkLightRequest(token, modeText, c.activeBookingId(), expected,
                                         c.allowedModes(), mode);

  // Правильний токен означає, що телефон мешканця активного бронювання на зв'язку
  if (result == LightResult::Ok || result == LightResult::NotAllowed) {
    device->phoneBookingId = c.activeBookingId();
  }
  if (result == LightResult::Ok) {
    device->controller.setMode(mode, millis());
    // Сервер одразу отримує новий режим і точніше рахує витрату світла
    device->sendNow = true;
  }

  device->lastLightResult = lightResultName(result);
  Serial.printf("[телефон] POST /light, режим \"%s\": %s\r\n", modeText.c_str(), lightResultName(result));

  JsonDocument response;
  response["result"] = lightResultName(result);
  addStatus(response);
  sendJson(lightResultHttpStatus(result), response);
}

void handleNotFound() {
  server.send(404, "application/json", "{\"error\":\"not found\"}");
}

}  // namespace

void localApiBegin(DeviceContext& context) {
  device = &context;
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/light", HTTP_POST, handleLight);
  server.onNotFound(handleNotFound);
  server.begin();
  isStarted = true;
}

bool localApiStarted() {
  return isStarted;
}

void localApiHandle() {
  if (isStarted) {
    server.handleClient();
  }
}
