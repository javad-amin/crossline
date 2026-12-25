#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct SavedWord {
  std::string word;
  std::string bookTitle;
  uint32_t fileOffset = 0;  // of its line in the vocabulary file
};

// The looked-up words in the file that VocabularyStore writes.
namespace wordList {

inline constexpr size_t MAX_WORDS = 1000;

// Latest look-up first. A word that was looked up more than once is listed once.
bool load(std::vector<SavedWord>& words);

bool readDefinition(const SavedWord& word, std::string& definition);

// Removes every look-up of the word. The file stays as it is if this fails.
bool remove(const std::string& word);

}  // namespace wordList
