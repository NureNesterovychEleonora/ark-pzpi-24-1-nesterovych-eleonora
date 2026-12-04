#pragma once

// Консоль послідовного порту (115200 бод): налаштування IoT-клієнта,
// перегляд стану, емуляція значень датчиків, скидання і перезавантаження

#include "app.h"

void consolePrintHelp();
void consolePoll(DeviceContext& device);
