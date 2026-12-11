#pragma once

// Драйвер датчиків, підключених до входів АЦП: терморезистор NTC, фоторезистор
// і потенціометр рівня води. У симуляторі Wokwi їх значення змінюються мишею.

#include "sensors.h"

class AnalogSensors : public habicore::SensorSource {
 public:
  void begin();
  habicore::Readings read();
};
