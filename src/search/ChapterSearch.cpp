#include "ChapterSearch.h"

#include <Epub/VisibleTextUtils.h>
#include <Epub/htmlEntities.h>
#include <LibraryText.h>
#include <Logging.h>
#include <Utf8.h>
#include <XmlParserUtils.h>

#include <algorithm>
#include <cstring>
#include <utility>

namespace {
constexpr size_t EXCERPT_BEFORE_BYTES = 40;
constexpr size_t EXCERPT_AFTER_BYTES = 90;
constexpr size_t RECENT_TEXT_BYTES = 512;

// Inline tags such as <i> can be in the middle of a word. All other tags end it.
bool isInline(const char* name) {
  static constexpr const char* NAMES[] = {"a",      "abbr", "b",    "bdi",  "bdo",  "big",   "cite", "code",
                                          "del",    "dfn",  "em",   "font", "i",    "ins",   "kbd",  "mark",
                                          "q",      "rb",   "ruby", "s",    "samp", "small", "span", "strike",
                                          "strong", "sub",  "sup",  "tt",   "u",    "var"};
  return std::any_of(std::begin(NAMES), std::end(NAMES),
                     [name](const char* inlineName) { return strcmp(name, inlineName) == 0; });
}

bool isSpace(const uint32_t codepoint) {
  return codepoint == ' ' || codepoint == '\n' || codepoint == '\r' || codepoint == '\t' || codepoint == 0xA0;
}
}  // namespace

ChapterSearch::ChapterSearch(const std::string& foldedPhrase, OnMatch onMatch)
    : phrase(foldedPhrase), onMatch(std::move(onMatch)), fallback(phrase.size(), 0), sources(phrase.size()) {
  for (size_t i = 1, length = 0; i < phrase.size(); ++i) {
    while (length > 0 && phrase[i] != phrase[length]) length = fallback[length - 1];
    if (phrase[i] == phrase[length]) ++length;
    fallback[i] = length;
  }
  parser = XML_ParserCreate(nullptr);
  if (!parser) {
    LOG_ERR("FIND", "Failed to create the parser");
    ok = false;
    return;
  }
  XML_SetUserData(parser, this);
  XML_SetElementHandler(parser, &ChapterSearch::startElement, &ChapterSearch::endElement);
  XML_SetCharacterDataHandler(parser, &ChapterSearch::characterData);
  // Named HTML entities such as &nbsp; are not part of XML and arrive here.
  XML_SetDefaultHandlerExpand(parser, &ChapterSearch::defaultData);
}

ChapterSearch::~ChapterSearch() { destroyXmlParser(parser); }

size_t ChapterSearch::write(const uint8_t* buffer, const size_t size) {
  if (ok &&
      XML_Parse(parser, reinterpret_cast<const char*>(buffer), static_cast<int>(size), XML_FALSE) != XML_STATUS_OK) {
    LOG_ERR("FIND", "Chapter is damaged: %s", XML_ErrorString(XML_GetErrorCode(parser)));
    ok = false;
  }
  return size;
}

bool ChapterSearch::finish() {
  if (ok && XML_Parse(parser, "", 0, XML_TRUE) != XML_STATUS_OK) ok = false;
  for (PendingMatch& waiting : pending) onMatch(std::move(waiting.match));
  pending.clear();
  return ok;
}

void ChapterSearch::startElement(void* userData, const XML_Char* name, const XML_Char**) {
  auto* self = static_cast<ChapterSearch*>(userData);
  if (strcmp(name, "body") == 0) self->insideBody = true;
  if (!self->insideBody) return;
  if (self->hiddenDepth > 0 || VisibleTextUtils::isNonVisibleElement(name)) ++self->hiddenDepth;
  if (!isInline(name)) self->addWordBreak();
}

void ChapterSearch::endElement(void* userData, const XML_Char* name) {
  auto* self = static_cast<ChapterSearch*>(userData);
  if (self->hiddenDepth > 0) --self->hiddenDepth;
  if (!isInline(name)) self->addWordBreak();
  if (strcmp(name, "body") == 0) self->insideBody = false;
}

void ChapterSearch::characterData(void* userData, const XML_Char* text, const int length) {
  auto* self = static_cast<ChapterSearch*>(userData);
  if (self->insideBody && self->hiddenDepth == 0) self->addText(text, static_cast<size_t>(length));
}

void ChapterSearch::defaultData(void* userData, const XML_Char* text, const int length) {
  if (length < 3 || text[0] != '&' || text[length - 1] != ';') return;
  const char* const value = lookupHtmlEntity(text, static_cast<size_t>(length));
  characterData(userData, value ? value : text, value ? static_cast<int>(strlen(value)) : length);
}

void ChapterSearch::addText(const char* text, const size_t length) {
  const auto* cursor = reinterpret_cast<const unsigned char*>(text);
  const auto* const end = cursor + length;
  while (cursor < end) {
    const auto* const start = cursor;
    const uint32_t codepoint = utf8NextCodepoint(&cursor);
    if (cursor == start) break;
    addCodepoint(codepoint, reinterpret_cast<const char*>(start), static_cast<size_t>(cursor - start));
    ++visibleOffset;
  }
}

void ChapterSearch::addCodepoint(const uint32_t codepoint, const char* bytes, const size_t length) {
  if (isSpace(codepoint)) {
    addWordBreak();
    return;
  }
  const Source source{visibleOffset, recentStart + recentText.size()};
  addToExcerpts(bytes, length);

  if (codepoint < 0x80) {
    const char c = static_cast<char>(codepoint);
    const bool upper = c >= 'A' && c <= 'Z';
    if (upper || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
      addFolded(upper ? static_cast<char>(c - 'A' + 'a') : c, source);
      return;
    }
  }
  const std::string folded = library::fold(std::string_view(bytes, length));
  if (!folded.empty()) {
    for (const char c : folded) addFolded(c, source);
  } else if (!utf8IsCombiningMark(codepoint) && codepoint != 0xAD) {  // a soft hyphen is inside a word
    addFolded(' ', source);
  }
}

void ChapterSearch::addWordBreak() {
  const Source source{visibleOffset, recentStart + recentText.size()};
  if (!recentText.empty() && recentText.back() != ' ') addToExcerpts(" ", 1);
  addFolded(' ', source);
}

void ChapterSearch::addFolded(const char c, const Source& source) {
  if (c == ' ' && lastWasSpace) return;
  lastWasSpace = c == ' ';
  sources[foldedCount++ % phrase.size()] = source;

  while (matched > 0 && phrase[matched] != c) matched = fallback[matched - 1];
  if (phrase[matched] == c) ++matched;
  if (matched == phrase.size()) {
    startMatch(sources[foldedCount % phrase.size()]);  // the oldest one
    matched = 0;
  }
}

void ChapterSearch::startMatch(const Source& source) {
  size_t start = source.textPosition > recentStart ? source.textPosition - recentStart : 0;
  if (start > EXCERPT_BEFORE_BYTES) {
    const size_t space = recentText.find(' ', start - EXCERPT_BEFORE_BYTES);
    if (space != std::string::npos && space < start) start = space + 1;
  } else {
    start = 0;
  }
  pending.push_back({{source.textOffset, recentText.substr(start)}, EXCERPT_AFTER_BYTES});
}

void ChapterSearch::addToExcerpts(const char* bytes, const size_t length) {
  for (auto waiting = pending.begin(); waiting != pending.end();) {
    // Ends at a word, so the text is never cut inside a character.
    if (waiting->missingBytes < length && bytes[0] == ' ') {
      onMatch(std::move(waiting->match));
      waiting = pending.erase(waiting);
      continue;
    }
    waiting->match.excerpt.append(bytes, length);
    waiting->missingBytes -= std::min(waiting->missingBytes, length);
    ++waiting;
  }

  if (recentText.size() + length > RECENT_TEXT_BYTES) {
    size_t drop = RECENT_TEXT_BYTES / 2;
    while (drop < recentText.size() && (static_cast<unsigned char>(recentText[drop]) & 0xC0) == 0x80) ++drop;
    recentText.erase(0, drop);
    recentStart += drop;
  }
  recentText.append(bytes, length);
}
