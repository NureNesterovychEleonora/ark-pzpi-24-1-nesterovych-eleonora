#pragma once

// Параметри IoT-клієнта, які зберігаються в енергонезалежній пам'яті
// і змінюються через консоль послідовного порту.

#include <string>

namespace habicore {

struct DeviceSettings {
  std::string ssid;       // назва мережі Wi-Fi
  std::string password;   // пароль Wi-Fi (порожній - відкрита мережа)
  std::string serverUrl;  // адреса сервера, наприклад https://host.wokwi.internal:3000
  std::string deviceKey;  // ключ пристрою кімнати (заголовок X-Device-Key)
  std::string caCert;     // сертифікат сервера у форматі PEM
  int intervalSec;        // інтервал вимірювань, с
};

const int kMinIntervalSec = 5;
const int kMaxIntervalSec = 300;

// Заводські налаштування: мережа симулятора Wokwi, сервер на комп'ютері, ключ кімнати 1.
// Сертифікат сервера за замовчуванням додає шар пристрою (файл server_cert.h).
DeviceSettings defaultSettings();

// Перевіряє і записує параметр key (ssid, pass, server, key, interval).
// Повертає порожній рядок або текст помилки.
std::string applySetting(DeviceSettings& settings, const std::string& key, const std::string& value);

// Чи задано все потрібне для обміну із сервером; missing - чого не вистачає
bool isReadyForServer(const DeviceSettings& settings, std::string& missing);

// Адреса для надсилання вимірювань: <serverUrl>/api/measurements
std::string measurementsUrl(const DeviceSettings& settings);

bool isPemCertificate(const std::string& text);

// Значення для показу в консолі: пароль і ключ приховано частково
std::string maskSecret(const std::string& value);

}  // namespace habicore
