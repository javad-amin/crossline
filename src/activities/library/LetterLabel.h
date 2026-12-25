#pragma once

#include <algorithm>
#include <string>

// Folded letters are lowercase; show the Latin ones as capitals.
inline std::string letterLabel(std::string folded) {
  std::transform(folded.begin(), folded.end(), folded.begin(),
                 [](const char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c; });
  return folded;
}
