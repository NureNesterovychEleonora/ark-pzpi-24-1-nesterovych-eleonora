#pragma once

#include <string>

// Токен світлової сесії: перші 16 символів HMAC-SHA256 від ключа пристрою
// і рядка "light-session:<номер бронювання>". Сервер обчислює такий самий токен
// під час поселення і передає його мешканцю.
std::string lightSessionToken(const std::string& deviceKey, long bookingId);
