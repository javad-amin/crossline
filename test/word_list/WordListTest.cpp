#include <HalStorage.h>
#include <gtest/gtest.h>

#include "util/LineReader.h"
#include "vocabulary/VocabularyStore.h"
#include "vocabulary/WordList.h"

namespace {
std::string line(const std::string& word, const std::string& definition, const std::string& title = "Book") {
  return R"({"v":1,"word":")" + word + R"(s","headword":")" + word + R"(","definition":")" + definition +
         R"(","title":")" + title + "\"}\n";
}

void save(const std::string& contents) { fake::add(VocabularyStore::FILE_PATH, contents); }

std::string saved() {
  const auto& bytes = fake::files.at(VocabularyStore::FILE_PATH)->bytes;
  return std::string(bytes.begin(), bytes.end());
}

class WordListTest : public ::testing::Test {
 protected:
  void SetUp() override { fake::reset(); }
  std::vector<SavedWord> words;
};
}  // namespace

TEST_F(WordListTest, MissingFileIsEmpty) {
  EXPECT_TRUE(wordList::load(words));
  EXPECT_TRUE(words.empty());
}

TEST_F(WordListTest, ListsLatestFirstWithoutRepeats) {
  save(line("run", "old") + line("walk", "to go", "Other") + "not json\n" + line("run", "new"));
  ASSERT_TRUE(wordList::load(words));
  ASSERT_EQ(words.size(), 2u);
  EXPECT_EQ(words[0].word, "run");
  EXPECT_EQ(words[1].word, "walk");
  EXPECT_EQ(words[1].bookTitle, "Other");

  std::string definition;
  ASSERT_TRUE(wordList::readDefinition(words[0], definition));
  EXPECT_EQ(definition, "new");
  ASSERT_TRUE(wordList::readDefinition(words[1], definition));
  EXPECT_EQ(definition, "to go");
}

TEST_F(WordListTest, RemovesEveryLookupOfAWord) {
  save(line("run", "old") + line("walk", "to go") + line("run", "new"));
  ASSERT_TRUE(wordList::remove("run"));
  EXPECT_EQ(saved(), line("walk", "to go"));
}

TEST_F(WordListTest, FailedRemovalKeepsTheFile) {
  const std::string before = line("run", "old") + line("walk", "to go");
  save(before);
  fake::failWritePath = std::string(VocabularyStore::FILE_PATH) + ".tmp";
  EXPECT_FALSE(wordList::remove("run"));
  EXPECT_EQ(saved(), before);

  // An unfinished line must not get lost.
  save(before + "{\"word\":");
  EXPECT_FALSE(wordList::remove("run"));
  EXPECT_EQ(saved(), before + "{\"word\":");
}

TEST_F(WordListTest, LineReaderSkipsOnlyTheLineThatDoesNotFit) {
  fake::add("/lines", "one\n" + std::string(40, 'x') + "\ntwo\nthree\nunfinished");
  HalFile file = Storage.open("/lines");
  char buffer[16];
  std::vector<std::pair<std::string, uint32_t>> lines;
  ASSERT_TRUE(forEachLine(file, buffer, sizeof(buffer), [&](const char* text, const size_t length, const uint32_t at) {
    lines.emplace_back(std::string(text, length), at);
  }));
  const std::vector<std::pair<std::string, uint32_t>> expected = {{"one", 0}, {"two", 45}, {"three", 49}};
  EXPECT_EQ(lines, expected);
}
