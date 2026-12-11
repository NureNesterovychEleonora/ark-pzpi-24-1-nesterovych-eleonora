#pragma once

// Рівень абстракції датчиків. Логіка пристрою працює з інтерфейсом SensorSource,
// тому джерело значень (симульовані в Wokwi чи фізичні датчики) можна замінити
// без змін у логіці контролю.

namespace habicore {

struct Readings {
  float waterLevel;   // рівень води в ємності, %
  float illuminance;  // освітленість, лк
  float temperature;  // температура, °C
};

class SensorSource {
 public:
  virtual ~SensorSource() {}
  virtual Readings read() = 0;
};

// Медіана масиву (масив змінюється - сортується)
float median(float* values, int count);

// Кілька зчитувань і медіана кожної величини - фільтр випадкових викидів
const int kMaxSamples = 9;
Readings readFiltered(SensorSource& source, int samples);

// ---------- Перетворення значень АЦП (0-4095) у фізичні величини ----------

const int kAdcMax = 4095;

// Терморезистор NTC (бета-коефіцієнт 3950) у дільнику напруги
float adcToTemperature(int raw);

// Фоторезистор (gamma 0.7, опір 50 кОм при 10 лк) у дільнику напруги з резистором 10 кОм
float adcToIlluminance(int raw);

// Повзунковий потенціометр - датчик рівня води, 0-100 %
float adcToWaterLevel(int raw);

}  // namespace habicore
