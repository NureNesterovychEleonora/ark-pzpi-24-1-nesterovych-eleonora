#pragma once

// Розбір текстових команд консолі послідовного порту

#include <string>

namespace habicore {

// Рядок консолі "set ssid My Wi-Fi" -> name = "set", arg = "ssid", value = "My Wi-Fi"
struct Command {
  std::string name;
  std::string arg;
  std::string value;
};

std::string trim(const std::string& text);

Command parseCommand(const std::string& line);

}  // namespace habicore
