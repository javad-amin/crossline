#include "WordList.h"

#include <ArduinoJson.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>
#include <memory>

#include "VocabularyStore.h"
#include "util/LineReader.h"

namespace {
constexpr size_t BUFFER_SIZE = 16 * 1024;

std::string wordOf(const JsonDocument& entry) {
  const char* const headword = entry["headword"] | "";
  return *headword ? headword : (entry["word"] | "");
}

JsonDocument fieldFilter() {
  JsonDocument filter;
  filter["word"] = true;
  filter["headword"] = true;
  filter["title"] = true;
  return filter;
}
}  // namespace

bool wordList::load(std::vector<SavedWord>& words) {
  words.clear();
  if (!Storage.exists(VocabularyStore::FILE_PATH)) return true;
  HalFile file = Storage.open(VocabularyStore::FILE_PATH);
  const auto buffer = makeUniqueNoThrow<char[]>(BUFFER_SIZE);
  if (!file || !buffer) return false;

  const JsonDocument filter = fieldFilter();
  JsonDocument entry;
  const bool ok =
      forEachLine(file, buffer.get(), BUFFER_SIZE, [&](const char* line, const size_t length, const uint32_t offset) {
        if (deserializeJson(entry, line, length, DeserializationOption::Filter(filter))) return;
        SavedWord saved{wordOf(entry), entry["title"] | "", offset};
        if (saved.word.empty()) return;
        const auto earlier = std::find_if(words.begin(), words.end(),
                                          [&saved](const SavedWord& other) { return other.word == saved.word; });
        if (earlier != words.end()) {
          words.erase(earlier);
        } else if (words.size() == MAX_WORDS) {
          words.erase(words.begin());
        }
        words.push_back(std::move(saved));
      });
  std::reverse(words.begin(), words.end());
  return ok;
}

bool wordList::readDefinition(const SavedWord& word, std::string& definition) {
  HalFile file = Storage.open(VocabularyStore::FILE_PATH);
  const auto buffer = makeUniqueNoThrow<char[]>(BUFFER_SIZE);
  if (!file || !buffer || !file.seek(word.fileOffset)) return false;
  const int got = file.read(buffer.get(), BUFFER_SIZE);
  if (got <= 0) return false;
  JsonDocument entry;
  // Stops at the end of the first object, so the lines after it do not matter.
  if (deserializeJson(entry, static_cast<const char*>(buffer.get()), static_cast<size_t>(got))) return false;
  definition = entry["definition"] | "";
  return !definition.empty();
}

bool wordList::remove(const std::string& word) {
  const std::string temporaryPath = std::string(VocabularyStore::FILE_PATH) + ".tmp";
  HalFile file = Storage.open(VocabularyStore::FILE_PATH);
  HalFile output;
  const auto buffer = makeUniqueNoThrow<char[]>(BUFFER_SIZE);
  if (!file || !buffer || !Storage.openFileForWrite("WORDS", temporaryPath, output)) return false;

  const JsonDocument filter = fieldFilter();
  JsonDocument entry;
  size_t handled = 0;
  bool written = true;
  const bool read = forEachLine(file, buffer.get(), BUFFER_SIZE, [&](char* line, const size_t length, const uint32_t) {
    const size_t lineSize = length + 1;
    handled += lineSize;
    const bool parsed =
        !deserializeJson(entry, static_cast<const char*>(line), length, DeserializationOption::Filter(filter));
    if (parsed && wordOf(entry) == word) return;
    line[length] = '\n';
    written = written && output.write(line, lineSize) == lineSize;
  });
  // The reader leaves out very long and unfinished lines. Do not lose them here.
  const bool complete = read && handled == file.fileSize();
  file.close();
  const bool closed = output.close();
  if (complete && written && closed && Storage.remove(VocabularyStore::FILE_PATH) &&
      Storage.rename(temporaryPath.c_str(), VocabularyStore::FILE_PATH)) {
    return true;
  }
  LOG_ERR("WORDS", "Failed to remove a word");
  if (Storage.exists(VocabularyStore::FILE_PATH)) Storage.remove(temporaryPath.c_str());
  return false;
}
