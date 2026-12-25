#pragma once

#include <Print.h>
#include <expat.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// Finds a phrase in the HTML of one chapter that is streamed into it. Ignores case, accents and punctuation.
class ChapterSearch final : public Print {
 public:
  struct Match {
    // Visible codepoint where the match starts, counted like ChapterHtmlSlimParser counts page starts.
    uint32_t textOffset = 0;
    std::string excerpt;
  };
  using OnMatch = std::function<void(Match&&)>;

  // The phrase must be folded with library::fold() and must not be empty.
  ChapterSearch(const std::string& foldedPhrase, OnMatch onMatch);
  ~ChapterSearch() override;
  ChapterSearch(const ChapterSearch&) = delete;
  ChapterSearch& operator=(const ChapterSearch&) = delete;

  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* buffer, size_t size) override;
  // Call after the last write. False if the chapter could not be read to the end.
  bool finish();

 private:
  struct PendingMatch {
    Match match;
    size_t missingBytes;
  };
  // Where a folded byte comes from.
  struct Source {
    uint32_t textOffset;
    size_t textPosition;
  };

  static void XMLCALL startElement(void* userData, const XML_Char* name, const XML_Char** attributes);
  static void XMLCALL endElement(void* userData, const XML_Char* name);
  static void XMLCALL characterData(void* userData, const XML_Char* text, int length);
  static void XMLCALL defaultData(void* userData, const XML_Char* text, int length);

  void addText(const char* text, size_t length);
  void addCodepoint(uint32_t codepoint, const char* bytes, size_t length);
  void addFolded(char c, const Source& source);
  void addWordBreak();
  void addToExcerpts(const char* bytes, size_t length);
  void startMatch(const Source& source);

  const std::string phrase;
  const OnMatch onMatch;
  // Longest start of the phrase that is also an end of its first n bytes (Knuth-Morris-Pratt).
  std::vector<size_t> fallback;
  // Sources of the last phrase.size() folded bytes.
  std::vector<Source> sources;
  size_t foldedCount = 0;
  size_t matched = 0;
  bool lastWasSpace = true;

  XML_Parser parser = nullptr;
  bool ok = true;
  bool insideBody = false;
  int hiddenDepth = 0;
  uint32_t visibleOffset = 0;

  // The end of the text so far, for the words before a match.
  std::string recentText;
  size_t recentStart = 0;
  std::vector<PendingMatch> pending;
};
