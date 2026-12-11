#include "outputs.h"

#include <Arduino.h>
#include "pins.h"

namespace {

void writeColor(int pin, bool isOn) {
  bool high = kRgbCommonAnode ? !isOn : isOn;
  digitalWrite(pin, high ? HIGH : LOW);
}

}  // namespace

void outputsBegin() {
  pinMode(kRedPin, OUTPUT);
  pinMode(kGreenPin, OUTPUT);
  pinMode(kBluePin, OUTPUT);
  pinMode(kLightPin, OUTPUT);
  showIndication(habicore::RgbLevel{false, false, false});
  setRoomLight(habicore::LightMode::Off);
}

void setRoomLight(habicore::LightMode mode) {
  analogWrite(kLightPin, habicore::lightModeBrightness(mode));
}

void showIndication(const habicore::RgbLevel& level) {
  writeColor(kRedPin, level.red);
  writeColor(kGreenPin, level.green);
  writeColor(kBluePin, level.blue);
}
