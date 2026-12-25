#include <LibraryText.h>
#include <gtest/gtest.h>

#include "search/ChapterSearch.h"

namespace {
using Matches = std::vector<ChapterSearch::Match>;

Matches searchHtml(const std::string& html, const std::string& phrase, const size_t chunk = 4096) {
  Matches matches;
  ChapterSearch search(library::fold(phrase),
                       [&matches](ChapterSearch::Match&& match) { matches.push_back(std::move(match)); });
  for (size_t at = 0; at < html.size(); at += chunk) {
    search.write(reinterpret_cast<const uint8_t*>(html.data()) + at, std::min(chunk, html.size() - at));
  }
  EXPECT_TRUE(search.finish());
  return matches;
}

Matches searchBody(const std::string& body, const std::string& phrase, const size_t chunk = 4096) {
  return searchHtml(
      "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.1//EN\" \"xhtml11.dtd\">"
      "<html><head><title>cat</title></head><body>" +
          body + "</body></html>",
      phrase, chunk);
}
}  // namespace

TEST(ChapterSearch, ReportsTheVisibleOffset) {
  const Matches matches = searchBody("<p>One cat.</p><p>Two cats</p>", "cat");
  ASSERT_EQ(matches.size(), 2u);
  EXPECT_EQ(matches[0].textOffset, 4u);
  EXPECT_EQ(matches[1].textOffset, 12u);
}

TEST(ChapterSearch, CountsCodepointsAndEntities) {
  // "åä&nbsp;" is three codepoints; hidden text does not count.
  const Matches matches = searchBody("<style>cat</style>\xC3\xA5\xC3\xA4&nbsp;cat", "cat");
  ASSERT_EQ(matches.size(), 1u);
  EXPECT_EQ(matches[0].textOffset, 3u);
}

TEST(ChapterSearch, IgnoresCaseAccentsAndPunctuation) {
  EXPECT_EQ(searchBody("The CAF\xC3\x89, however", "cafe however").size(), 1u);
  EXPECT_EQ(searchBody("sm\xC3\xB6rg\xC3\xA5s", "smorgas").size(), 1u);
  EXPECT_EQ(searchBody("co\xC2\xADoperate", "cooperate").size(), 1u);
}

TEST(ChapterSearch, FindsPersian) {
  const std::string word = "کتاب";
  const Matches matches = searchBody("<p>این " + word + " است</p>", word);
  ASSERT_EQ(matches.size(), 1u);
  EXPECT_EQ(matches[0].textOffset, 4u);
}

TEST(ChapterSearch, InlineTagsDoNotSplitWordsButParagraphsDo) {
  EXPECT_EQ(searchBody("<p><b>C</b>at</p>", "cat").size(), 1u);
  EXPECT_EQ(searchBody("<p>ca</p><p>t</p>", "cat").size(), 0u);
  EXPECT_EQ(searchBody("<p>black</p><p>cat</p>", "black cat").size(), 1u);
}

TEST(ChapterSearch, OverlappingStartsAreFound) { EXPECT_EQ(searchBody("aab aaab", "aab").size(), 2u); }

TEST(ChapterSearch, ExcerptHasTheWordsAroundTheMatch) {
  const std::string filler = "some words that fill the line and then a few more of them ";
  const Matches matches = searchBody("<p>" + filler + "the\n  black cat sat " + filler + filler + "</p>", "cat");
  ASSERT_EQ(matches.size(), 1u);
  const std::string& excerpt = matches[0].excerpt;
  EXPECT_NE(excerpt.find("the black cat sat some words"), std::string::npos) << excerpt;
  EXPECT_LT(excerpt.size(), 160u);
  EXPECT_NE(excerpt.front(), ' ');
}

TEST(ChapterSearch, ResultDoesNotDependOnTheChunkSize) {
  std::string body;
  for (int i = 0; i < 60; ++i) body += "<p>Raden \xC3\xA4r l\xC3\xA5ng &amp; <i>kat</i>ten sover.</p>\n";
  const Matches whole = searchBody(body, "katten");
  ASSERT_EQ(whole.size(), 60u);
  for (const size_t chunk : {1u, 7u, 64u}) {
    const Matches parts = searchBody(body, "katten", chunk);
    ASSERT_EQ(parts.size(), whole.size());
    for (size_t i = 0; i < whole.size(); ++i) {
      EXPECT_EQ(parts[i].textOffset, whole[i].textOffset);
      EXPECT_EQ(parts[i].excerpt, whole[i].excerpt);
    }
  }
}
