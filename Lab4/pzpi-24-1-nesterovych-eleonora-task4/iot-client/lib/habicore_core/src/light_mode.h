#pragma once

// Режими світла кімнати. Назви та потужності збігаються з параметрами сервера
// (поле lightMode вимірювання і системний параметр lightModePower).

#include <cstdint>
#include <string>

namespace habicore {

enum class LightMode : uint8_t { Off = 0, Low = 1, Medium = 2, High = 3 };

const int kLightModeCount = 4;

// Набір режимів як бітова маска: біт з номером режиму встановлено, якщо режим дозволено
typedef uint8_t ModeMask;

inline ModeMask maskOf(LightMode mode) {
  return static_cast<ModeMask>(1u << static_cast<uint8_t>(mode));
}

const ModeMask kOnlyOff = 0x01;
const ModeMask kAllModes = 0x0F;

const char* lightModeName(LightMode mode);
bool parseLightMode(const std::string& text, LightMode& mode);

// Потужність режиму в умовних одиницях на годину (off 0, low 1, medium 2, high 3)
int lightModePower(LightMode mode);

// Яскравість світлодіода освітлення кімнати (ШІМ, 0-255)
uint8_t lightModeBrightness(LightMode mode);

// Найяскравіший дозволений режим (якщо нічого не дозволено - off)
LightMode highestAllowed(ModeMask allowed);

// Перелік режимів через кому, наприклад "off,low"
std::string maskToString(ModeMask mask);

}  // namespace habicore
