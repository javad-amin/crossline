#pragma once

// Narrowing a sorted shelf one letter at a time.
//
// Both sorted orders are contiguous by key prefix, so a prefix is a row range
// found by binary search instead of a scan of every book.

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "LibraryFormat.h"

namespace library {

using SortKeyBytes = std::array<char, CLIX_SORT_KEY_BYTES>;
// Reads the key the build sorted `row` by, in ascending order.
using SortKeyReader = std::function<bool(uint16_t row, SortKeyBytes& out)>;

struct LetterRange {
  uint16_t first = 0;
  uint16_t count = 0;
};

// Zero-padded key, or all 0xFF for an empty author, matching the index build.
SortKeyBytes titleSortKey(std::string_view fold);
SortKeyBytes authorSortKey(std::string_view displayAuthor);

// Ascending rows whose key starts with `prefix`. False on a read failure.
bool findLetterRange(uint16_t total, const SortKeyReader& readKey, std::string_view prefix, LetterRange& out);

// Distinct characters that follow a prefix of `prefixLen` bytes within `range`,
// in shelf order. False on a read failure.
bool nextLetters(const LetterRange& range, const SortKeyReader& readKey, size_t prefixLen,
                 std::vector<std::string>& out);

}  // namespace library
