#include "analog_sensors.h"

#include <Arduino.h>
#include "pins.h"

using namespace habicore;

void AnalogSensors::begin() {
  analogReadResolution(12);  // значення 0-4095
  pinMode(kTemperaturePin, INPUT);
  pinMode(kLightSensorPin, INPUT);
  pinMode(kWaterLevelPin, INPUT);
}

Readings AnalogSensors::read() {
  Readings r;
  r.temperature = adcToTemperature(analogRead(kTemperaturePin));
  r.illuminance = adcToIlluminance(analogRead(kLightSensorPin));
  r.waterLevel = adcToWaterLevel(analogRead(kWaterLevelPin));
  return r;
}
