#pragma once

// Керування світлодіодами: освітлення кімнати і RGB-індикація стану

#include "indication.h"
#include "light_mode.h"

void outputsBegin();
void setRoomLight(habicore::LightMode mode);
void showIndication(const habicore::RgbLevel& level);
