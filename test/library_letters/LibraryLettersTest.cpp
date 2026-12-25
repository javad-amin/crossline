#include <gtest/gtest.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#include "LibraryLetters.h"
#include "LibraryText.h"
#include "activities/library/LetterGridLayout.h"

using library::findLetterRange;
using library::LetterRange;
using library::nextLetters;
using library::SortKeyBytes;

namespace {

struct Shelf {
  std::vector<SortKeyBytes> keys;
  int reads = 0;

  explicit Shelf(std::vector<SortKeyBytes> unsorted) : keys(std::move(unsorted)) {
    std::sort(keys.begin(), keys.end(),
              [](const SortKeyBytes& a, const SortKeyBytes& b) { return memcmp(a.data(), b.data(), a.size()) < 0; });
  }
  static Shelf ofTitles(const std::vector<std::string>& titles) {
    std::vector<SortKeyBytes> keys;
    for (const auto& title : titles) keys.push_back(library::titleSortKey(library::fold(title)));
    return Shelf(std::move(keys));
  }
  static Shelf ofAuthors(const std::vector<std::string>& authors) {
    std::vector<SortKeyBytes> keys;
    for (const auto& author : authors) keys.push_back(library::authorSortKey(author));
    return Shelf(std::move(keys));
  }

  library::SortKeyReader reader() {
    return [this](const uint16_t row, SortKeyBytes& out) {
      reads++;
      if (row >= keys.size()) return false;
      out = keys[row];
      return true;
    };
  }
  LetterRange range(const std::string& prefix) {
    LetterRange found;
    EXPECT_TRUE(findLetterRange(static_cast<uint16_t>(keys.size()), reader(), prefix, found));
    return found;
  }
  std::vector<std::string> letters(const std::string& prefix) {
    std::vector<std::string> found;
    EXPECT_TRUE(nextLetters(range(prefix), reader(), prefix.size(), found));
    return found;
  }
};

using Letters = std::vector<std::string>;

}  // namespace

TEST(LibraryLetters, OffersOnlyLettersThatLeadToABook) {
  auto shelf = Shelf::ofTitles({"Dune", "Design Patterns", "Émile", "1984", "Dracula", "Zorba", "Der Prozess"});
  EXPECT_EQ(shelf.letters(""), (Letters{"1", "d", "e", "z"}));
  EXPECT_EQ(shelf.letters("d"), (Letters{"e", "r", "u"}));
  EXPECT_EQ(shelf.letters("de"), (Letters{"r", "s"}));
  EXPECT_EQ(shelf.range("d").first, 1);
  EXPECT_EQ(shelf.range("d").count, 4);
  EXPECT_EQ(shelf.range("de").count, 2);
  EXPECT_EQ(shelf.range("x").count, 0);
}

TEST(LibraryLetters, KeepsATitleThatEndsAtThePrefix) {
  auto shelf = Shelf::ofTitles({"It", "It Ends", "Italy"});
  EXPECT_EQ(shelf.range("it").count, 3);
  EXPECT_EQ(shelf.letters("it"), (Letters{" ", "a"}));
}

TEST(LibraryLetters, AuthorsUseTheSurnameAndSkipUnknownOnes) {
  auto shelf = Shelf::ofAuthors({"Stephen King", "Ursula Le Guin", "", "Rudyard Kipling", "Jane Austen"});
  EXPECT_EQ(shelf.letters(""), (Letters{"a", "g", "k"}));
  EXPECT_EQ(shelf.range("ki").count, 2);
}

TEST(LibraryLetters, HandlesMultiByteLetters) {
  auto shelf = Shelf::ofTitles({"Война и мир", "Вий", "Анна Каренина"});
  EXPECT_EQ(shelf.letters(""), (Letters{"А", "В"}));
  EXPECT_EQ(shelf.range("В").count, 2);
}

TEST(LibraryLetters, StopsAtTheWidthTheShelfIsSortedBy) {
  auto shelf = Shelf::ofTitles({"abcdefghijklmn", "abcdefghijklzz"});
  EXPECT_EQ(shelf.letters("abcdefghijk"), (Letters{"l"}));
  EXPECT_TRUE(shelf.letters("abcdefghijkl").empty());
  EXPECT_EQ(shelf.range("abcdefghijkl").count, 2);
}

TEST(LibraryLetters, ReadsAFractionOfALargeShelf) {
  std::vector<std::string> titles;
  for (int i = 0; i < 4096; i++) {
    titles.push_back(std::string(1, static_cast<char>('a' + i % 26)) + static_cast<char>('a' + i / 26 % 26) +
                     std::to_string(i));
  }
  auto shelf = Shelf::ofTitles(titles);
  EXPECT_EQ(shelf.letters("").size(), 26u);
  EXPECT_LT(shelf.reads, 450);
}

TEST(LibraryLetters, ReportsReadFailures) {
  const library::SortKeyReader broken = [](uint16_t, SortKeyBytes&) { return false; };
  LetterRange range;
  Letters letters;
  EXPECT_FALSE(findLetterRange(3, broken, "a", range));
  EXPECT_FALSE(nextLetters({0, 3}, broken, 0, letters));
}

TEST(LetterGridLayout, EveryKeyFitsAndCanBeTapped) {
  for (const Rect area : {Rect{12, 90, 456, 640}, Rect{12, 90, 776, 320}}) {
    for (int count = 1; count <= LetterGridLayout::PAGE_SIZE; count++) {
      const auto grid = LetterGridLayout::forCount(area, count);
      for (int i = 0; i < count; i++) {
        const Rect cell = grid.cell(i);
        EXPECT_LE(cell.x + cell.width, area.x + area.width) << count;
        EXPECT_LE(cell.y + cell.height, area.y + area.height) << count;
        EXPECT_GE(cell.height, 44) << count;
        EXPECT_EQ(grid.hit(cell.x + cell.width / 2, cell.y + cell.height / 2), i) << count;
      }
      EXPECT_EQ(grid.hit(area.x - 1, area.y), -1);
    }
  }
}
