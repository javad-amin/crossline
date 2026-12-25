#pragma once

#include <BidiUtils.h>
#include <EpdFontFamily.h>
#include <GfxRenderer.h>
#include <Utf8.h>

#include <algorithm>
#include <string>

#include "fontIds.h"

// The handwriting font covers Latin only and draws nothing for other letters.
// The menu font also has Arabic, Persian and Hebrew.
inline int fontForNoteText(const GfxRenderer& renderer, const int preferredFontId, const std::string& text) {
  if (preferredFontId != NOTES_HAND_12_FONT_ID) return preferredFontId;
  const auto font = renderer.getFontMap().find(NOTES_HAND_12_FONT_ID);
  if (font == renderer.getFontMap().end()) return UI_10_FONT_ID;
  const auto* cursor = reinterpret_cast<const unsigned char*>(text.c_str());
  while (const uint32_t cp = utf8NextCodepoint(&cursor)) {
    if (cp >= ' ' && !font->second.hasCodepoint(cp)) return UI_10_FONT_ID;
  }
  return NOTES_HAND_12_FONT_ID;
}

inline bool isRtlParagraph(const std::string& text) { return BidiUtils::detectParagraphLevel(text.c_str()) == 1; }

// Draws one line that fits in width. Right-to-left lines start at the right edge.
inline void drawNoteLine(const GfxRenderer& renderer, const int fontId, const int x, const int y, const int width,
                         const std::string& line, const bool rtl) {
  const auto direction = rtl ? BidiUtils::BidiBaseDir::RTL : BidiUtils::BidiBaseDir::LTR;
  const int indent =
      rtl ? std::max(0, width - renderer.getTextWidth(fontId, line.c_str(), EpdFontFamily::REGULAR, direction)) : 0;
  renderer.drawText(fontId, x + indent, y, line.c_str(), true, EpdFontFamily::REGULAR, direction);
}
