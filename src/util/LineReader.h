#pragma once

#include <HalStorage.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// Calls onLine(char* line, size_t length, uint32_t fileOffset) for every complete line, without the newline.
// The line ends with a NUL and is valid during the call only. Lines that do not fit in the buffer and an
// unfinished last line are left out. Reads in large blocks: a seek for every line takes seconds in a long file.
template <typename OnLine>
bool forEachLine(HalFile& file, char* buffer, const size_t bufferSize, OnLine&& onLine) {
  const size_t capacity = bufferSize - 1;
  size_t buffered = 0;
  uint32_t bufferOffset = 0;
  bool skipping = false;
  while (true) {
    const int got = file.read(buffer + buffered, capacity - buffered);
    if (got < 0) return false;
    if (got == 0) return true;
    buffered += got;
    char* line = buffer;
    char* const end = buffer + buffered;
    while (char* const newline = static_cast<char*>(memchr(line, '\n', end - line))) {
      *newline = '\0';
      if (!skipping) onLine(line, static_cast<size_t>(newline - line), bufferOffset + (line - buffer));
      skipping = false;
      line = newline + 1;
    }
    const size_t rest = end - line;
    if (rest == capacity) {
      skipping = true;
      bufferOffset += buffered;
      buffered = 0;
      continue;
    }
    memmove(buffer, line, rest);
    bufferOffset += buffered - rest;
    buffered = rest;
  }
}
