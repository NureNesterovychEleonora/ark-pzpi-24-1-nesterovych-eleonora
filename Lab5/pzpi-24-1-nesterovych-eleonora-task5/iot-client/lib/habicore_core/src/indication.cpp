#include "indication.h"

namespace habicore {

const char* indicationName(Indication indication) {
  switch (indication) {
    case Indication::Violation:
      return "перевищення (червоний)";
    case Indication::WaitingPhone:
      return "очікування телефона (синій, блимає)";
    default:
      return "норма (зелений)";
  }
}

Indication chooseIndication(RoomState state, bool hasBooking, bool phoneLinked) {
  if (state == RoomState::Violation) {
    return Indication::Violation;
  }
  if (hasBooking && !phoneLinked) {
    return Indication::WaitingPhone;
  }
  return Indication::Normal;
}

RgbLevel indicationLevel(Indication indication, unsigned long nowMs) {
  RgbLevel level = {false, false, false};
  switch (indication) {
    case Indication::Violation:
      level.red = true;
      break;
    case Indication::WaitingPhone:
      level.blue = (nowMs % kBlinkPeriodMs) < kBlinkPeriodMs / 2;
      break;
    default:
      level.green = true;
      break;
  }
  return level;
}

}  // namespace habicore
