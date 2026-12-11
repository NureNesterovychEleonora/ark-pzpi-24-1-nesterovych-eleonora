#pragma once

// Підключення компонентів до ESP32 DevKit у схемі симулятора Wokwi (файл diagram.json)

// RGB-світлодіод індикації стану (спільний катод)
const int kRedPin = 25;
const int kGreenPin = 26;
const int kBluePin = 27;

// true - RGB-світлодіод зі спільним анодом (колір вмикається низьким рівнем)
const bool kRgbCommonAnode = false;

// Світлодіод освітлення кімнати (яскравість задається ШІМ)
const int kLightPin = 32;

// Аналогові датчики (входи АЦП1, які працюють разом із Wi-Fi)
const int kTemperaturePin = 34;  // терморезистор NTC
const int kLightSensorPin = 35;  // модуль фоторезистора, вихід AO
const int kWaterLevelPin = 36;   // повзунковий потенціометр (рівень води), вивід VP
