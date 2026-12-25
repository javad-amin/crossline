#pragma once

#include <string>

// Folded letters are lowercase; show the Latin ones as capitals.
inline std::string letterLabel(std::string folded) {
  for (char& c : folded) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
  }
  return folded;
}
