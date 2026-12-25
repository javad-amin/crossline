#pragma once

#include <cstdio>
#include <cstring>

// Crossline versions are the CrossPoint version plus a Crossline release number, such as 2.1.0.3.
namespace firmware_version {

constexpr int PART_COUNT = 4;

// Release tags can start with "v"; file names and versions do not.
inline const char* withoutPrefix(const char* version) { return version[0] == 'v' ? version + 1 : version; }

// A missing Crossline number counts as 0. False if the CrossPoint part is incomplete.
inline bool parse(const char* version, int (&parts)[PART_COUNT]) {
  parts[3] = 0;
  return sscanf(withoutPrefix(version), "%d.%d.%d.%d", &parts[0], &parts[1], &parts[2], &parts[3]) >= 3;
}

inline bool isNewer(const char* latest, const char* current) {
  int latestParts[PART_COUNT] = {};
  int currentParts[PART_COUNT] = {};
  if (!parse(latest, latestParts) || !parse(current, currentParts)) return false;
  for (int i = 0; i < PART_COUNT; i++) {
    if (latestParts[i] != currentParts[i]) return latestParts[i] > currentParts[i];
  }
  // The release replaces its own release candidates.
  return strstr(current, "-rc") != nullptr && strstr(latest, "rc") == nullptr;
}

}  // namespace firmware_version
