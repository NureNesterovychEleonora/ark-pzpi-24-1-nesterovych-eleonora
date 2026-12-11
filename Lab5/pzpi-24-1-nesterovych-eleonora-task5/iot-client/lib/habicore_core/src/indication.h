#pragma once

// Світлодіодна індикація стану кімнати (RGB-світлодіод):
// зелений - норма, червоний - перевищення ліміту або температура поза діапазоном,
// синій, що блимає, - очікування першої команди з телефона мешканця під час бронювання.

#include "resource_control.h"

namespace habicore {

enum class Indication : uint8_t { Normal = 0, Violation = 1, WaitingPhone = 2 };

const char* indicationName(Indication indication);

// Перевищення має найвищий пріоритет; очікування телефона показується, коли є активне
// бронювання, а телефон мешканця ще не надіслав команду з правильним токеном
Indication chooseIndication(RoomState state, bool hasBooking, bool phoneLinked);

struct RgbLevel {
  bool red;
  bool green;
  bool blue;
};

const unsigned long kBlinkPeriodMs = 1000;

// Які кольори світлодіода увімкнені в момент nowMs
RgbLevel indicationLevel(Indication indication, unsigned long nowMs);

}  // namespace habicore
