#pragma once

// Перевірка команди світла, яку телефон мешканця надсилає на локальний HTTP-інтерфейс пристрою

#include <string>
#include "light_mode.h"

namespace habicore {

enum class LightResult : uint8_t { Ok = 0, BadRequest = 1, NoBooking = 2, BadToken = 3, NotAllowed = 4 };

const char* lightResultName(LightResult result);
int lightResultHttpStatus(LightResult result);

// Команда приймається, якщо: режим відомий, у кімнаті є активне бронювання,
// токен світлової сесії збігається з очікуваним і режим зараз дозволено.
LightResult checkLightRequest(const std::string& token, const std::string& modeText,
                              long bookingId, const std::string& expectedToken,
                              ModeMask allowedModes, LightMode& mode);

}  // namespace habicore
