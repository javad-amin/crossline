#pragma once

#include <HalStorage.h>

#include <cstddef>

// Reads up to `bufferSize - 1` bytes into `buffer` and null-terminates it. Returns the bytes read, 0 on failure.
inline size_t readFileToBuffer(const char* path, char* buffer, const size_t bufferSize) {
  if (!buffer || bufferSize == 0) return 0;
  buffer[0] = '\0';
  HalFile file;
  if (!Storage.openFileForRead("RFB", path, file) || file.isDirectory()) return 0;
  const int read = file.read(buffer, bufferSize - 1);
  const size_t length = read > 0 ? static_cast<size_t>(read) : 0;
  buffer[length] = '\0';
  return length;
}
