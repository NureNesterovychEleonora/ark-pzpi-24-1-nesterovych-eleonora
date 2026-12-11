#include "commands.h"

namespace habicore {

namespace {

const char kSpaces[] = " \t\r\n";

// Відділяє перше слово рядка; rest - решта рядка без початкових пробілів
std::string takeWord(const std::string& text, std::string& rest) {
  size_t end = text.find_first_of(kSpaces);
  if (end == std::string::npos) {
    rest = "";
    return text;
  }
  rest = trim(text.substr(end));
  return text.substr(0, end);
}

}  // namespace

std::string trim(const std::string& text) {
  size_t first = text.find_first_not_of(kSpaces);
  if (first == std::string::npos) {
    return "";
  }
  size_t last = text.find_last_not_of(kSpaces);
  return text.substr(first, last - first + 1);
}

Command parseCommand(const std::string& line) {
  Command command;
  std::string rest;
  command.name = takeWord(trim(line), rest);
  command.arg = takeWord(rest, command.value);
  return command;
}

}  // namespace habicore
