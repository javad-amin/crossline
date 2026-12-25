#include "LibraryLetters.h"

#include <algorithm>
#include <cstring>

#include "LibraryText.h"

namespace library {

namespace {

constexpr unsigned char UNKNOWN_KEY_BYTE = 0xFF;

size_t utf8Length(const unsigned char lead) {
  if (lead < 0x80) return 1;
  if (lead < 0xE0) return 2;
  if (lead < 0xF0) return 3;
  return 4;
}

// First row in [low, high) for which `before` is false.
template <typename Before>
bool partitionRow(uint16_t low, uint16_t high, const SortKeyReader& readKey, const Before& before, uint16_t& out) {
  while (low < high) {
    const uint16_t middle = low + (high - low) / 2;
    SortKeyBytes key{};
    if (!readKey(middle, key)) return false;
    if (before(key)) {
      low = middle + 1;
    } else {
      high = middle;
    }
  }
  out = low;
  return true;
}

}  // namespace

SortKeyBytes titleSortKey(const std::string_view fold) {
  SortKeyBytes key{};
  memcpy(key.data(), fold.data(), std::min(fold.size(), key.size()));
  return key;
}

SortKeyBytes authorSortKey(const std::string_view displayAuthor) {
  const std::string surname = surnameKey(displayAuthor);
  if (!surname.empty()) return titleSortKey(surname);
  SortKeyBytes unknown;
  unknown.fill(static_cast<char>(UNKNOWN_KEY_BYTE));
  return unknown;
}

bool findLetterRange(const uint16_t total, const SortKeyReader& readKey, const std::string_view prefix,
                     LetterRange& out) {
  out = {};
  const size_t length = std::min(prefix.size(), CLIX_SORT_KEY_BYTES);
  uint16_t first = 0;
  uint16_t end = 0;
  if (!partitionRow(
          0, total, readKey, [&](const SortKeyBytes& key) { return memcmp(key.data(), prefix.data(), length) < 0; },
          first) ||
      !partitionRow(
          first, total, readKey,
          [&](const SortKeyBytes& key) { return memcmp(key.data(), prefix.data(), length) <= 0; }, end)) {
    return false;
  }
  out = {first, static_cast<uint16_t>(end - first)};
  return true;
}

bool nextLetters(const LetterRange& range, const SortKeyReader& readKey, const size_t prefixLen,
                 std::vector<std::string>& out) {
  out.clear();
  if (prefixLen >= CLIX_SORT_KEY_BYTES) return true;

  const uint16_t end = range.first + range.count;
  uint16_t row = range.first;
  while (row < end) {
    SortKeyBytes key{};
    if (!readKey(row, key)) return false;
    const auto lead = static_cast<unsigned char>(key[prefixLen]);
    if (lead == UNKNOWN_KEY_BYTE) break;

    const size_t length = utf8Length(lead);
    // A character cut by the key width cannot be told apart from its neighbours.
    const bool complete = prefixLen + length <= CLIX_SORT_KEY_BYTES;
    if (lead != 0 && complete) out.emplace_back(key.data() + prefixLen, length);

    const size_t compared = std::min(prefixLen + length, CLIX_SORT_KEY_BYTES);
    const auto sameLetter = [&](const SortKeyBytes& other) { return memcmp(other.data(), key.data(), compared) <= 0; };
    if (!partitionRow(row + 1, end, readKey, sameLetter, row)) return false;
  }
  return true;
}

}  // namespace library
