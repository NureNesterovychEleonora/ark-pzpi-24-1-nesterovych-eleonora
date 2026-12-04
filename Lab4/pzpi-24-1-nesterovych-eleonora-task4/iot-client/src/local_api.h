#pragma once

// Локальний HTTP-інтерфейс пристрою для телефона мешканця (порт 80):
//   GET  /status - стан кімнати, режим світла, дозволені режими, номер бронювання;
//   POST /light  - зміна режиму світла, тіло {"token": "<токен світлової сесії>", "mode": "low"}.
// У симуляторі Wokwi порт 80 пристрою доступний на комп'ютері як http://localhost:8180
// (налаштування [[net.forward]] у файлі wokwi.toml).

#include "app.h"

const int kLocalApiPort = 80;

// Запуск після першого підключення до Wi-Fi (мережевий стек має бути ініціалізовано)
void localApiBegin(DeviceContext& device);
bool localApiStarted();

// Обробка запитів; викликається на кожному проході головного циклу
void localApiHandle();
