#include "light_mode.h"

namespace habicore {

namespace {

const char* const kNames[kLightModeCount] = {"off", "low", "medium", "high"};
const uint8_t kBrightness[kLightModeCount] = {0, 40, 120, 255};

}  // namespace

const char* lightModeName(LightMode mode) {
  return kNames[static_cast<uint8_t>(mode)];
}

bool parseLightMode(const std::string& text, LightMode& mode) {
  for (int i = 0; i < kLightModeCount; i++) {
    if (text == kNames[i]) {
      mode = static_cast<LightMode>(i);
      return true;
    }
  }
  return false;
}

int lightModePower(LightMode mode) {
  return static_cast<int>(mode);
}

uint8_t lightModeBrightness(LightMode mode) {
  return kBrightness[static_cast<uint8_t>(mode)];
}

LightMode highestAllowed(ModeMask allowed) {
  for (int i = kLightModeCount - 1; i > 0; i--) {
    LightMode mode = static_cast<LightMode>(i);
    if (allowed & maskOf(mode)) {
      return mode;
    }
  }
  return LightMode::Off;
}

std::string maskToString(ModeMask mask) {
  std::string result;
  for (int i = 0; i < kLightModeCount; i++) {
    if (mask & maskOf(static_cast<LightMode>(i))) {
      if (!result.empty()) {
        result += ",";
      }
      result += kNames[i];
    }
  }
  return result;
}

}  // namespace habicore
