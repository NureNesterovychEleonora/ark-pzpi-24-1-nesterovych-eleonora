#include "sensors.h"

#include <algorithm>
#include <cmath>

namespace habicore {

namespace {

const float kNtcBeta = 3950.0f;
const float kKelvinAt25 = 298.15f;
const float kKelvinOffset = 273.15f;

const float kLdrGamma = 0.7f;
const float kLdrRl10 = 50.0f;           // опір фоторезистора при 10 лк, кОм
const float kDividerResistor = 10000.0f;
const float kMaxIlluminance = 100000.0f;

// Крайні значення АЦП дають ділення на нуль, тому вони обмежуються
int clampRaw(int raw) {
  return std::max(1, std::min(kAdcMax - 1, raw));
}

}  // namespace

float median(float* values, int count) {
  std::sort(values, values + count);
  if (count % 2 == 1) {
    return values[count / 2];
  }
  return (values[count / 2 - 1] + values[count / 2]) / 2.0f;
}

Readings readFiltered(SensorSource& source, int samples) {
  samples = std::max(1, std::min(samples, kMaxSamples));
  float water[kMaxSamples];
  float light[kMaxSamples];
  float temp[kMaxSamples];

  for (int i = 0; i < samples; i++) {
    Readings r = source.read();
    water[i] = r.waterLevel;
    light[i] = r.illuminance;
    temp[i] = r.temperature;
  }

  Readings result;
  result.waterLevel = median(water, samples);
  result.illuminance = median(light, samples);
  result.temperature = median(temp, samples);
  return result;
}

float adcToTemperature(int raw) {
  float value = static_cast<float>(clampRaw(raw));
  float kelvin = 1.0f / (std::log(1.0f / (kAdcMax / value - 1.0f)) / kNtcBeta + 1.0f / kKelvinAt25);
  return kelvin - kKelvinOffset;
}

float adcToIlluminance(int raw) {
  float share = static_cast<float>(clampRaw(raw)) / kAdcMax;  // частка напруги живлення
  float resistance = kDividerResistor * share / (1.0f - share);
  float lux = std::pow(kLdrRl10 * 1e3f * std::pow(10.0f, kLdrGamma) / resistance, 1.0f / kLdrGamma);
  return std::min(lux, kMaxIlluminance);
}

float adcToWaterLevel(int raw) {
  int value = std::max(0, std::min(kAdcMax, raw));
  return 100.0f * value / kAdcMax;
}

}  // namespace habicore
