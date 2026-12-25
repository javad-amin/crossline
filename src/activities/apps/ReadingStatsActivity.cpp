#include "ReadingStatsActivity.h"

#include <BidiUtils.h>
#include <GfxRenderer.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <string>
#include <utility>

#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "sync/ReadingSessionLog.h"

namespace {
constexpr int SECTION_GAP = 16;
constexpr int CHART_HEIGHT = 110;
constexpr int BAR_GAP = 12;
constexpr int BOOK_ROW_PADDING = 12;

std::string formatDuration(const uint32_t seconds) {
  const unsigned minutes = (seconds + 30) / 60;
  char text[32];
  if (minutes >= 60) {
    snprintf(text, sizeof(text), tr(STR_STATS_HOURS_MINUTES), minutes / 60, minutes % 60);
  } else {
    snprintf(text, sizeof(text), tr(STR_STATS_MINUTES), minutes);
  }
  return text;
}

std::string formatDays(const int days) {
  if (days == 1) return tr(STR_STATS_ONE_DAY);
  char text[24];
  snprintf(text, sizeof(text), tr(STR_STATS_DAYS), days);
  return text;
}

std::string bookDetails(const BookReadingStats& book) {
  std::string details = formatDuration(book.seconds) + ", " + std::to_string(book.progressBp / 100) + "%";
  if (const uint32_t left = book.secondsLeft(); left > 0) {
    char text[64];
    snprintf(text, sizeof(text), tr(STR_STATS_TIME_LEFT), formatDuration(left).c_str());
    details += std::string(", ") + text;
  }
  return details;
}
}  // namespace

void ReadingStatsActivity::onEnter() {
  Activity::onEnter();
  requestUpdate();
}

void ReadingStatsActivity::load() {
  ReadingStats loaded;
  const bool ok = readingSessionLog::loadStats(loaded, bookPath);
  RenderLock lock(*this);
  stats = std::move(loaded);
  state = ok ? State::Ready : State::Unavailable;
}

void ReadingStatsActivity::scrollBooks(const int pages) {
  const int count = static_cast<int>(stats.books().size());
  const int target = std::max(0, firstBook + pages * booksPerPage);
  if (target >= count || target == firstBook) return;
  {
    RenderLock lock(*this);
    firstBook = target;
  }
  requestUpdate();
}

void ReadingStatsActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    finish();
    return;
  }
  if (state == State::Loading) {
    if (!loadingShown) return;
    load();
    requestUpdate();
    return;
  }
  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Right) {
    finish();
  } else if (swipe == MappedInputManager::SwipeDir::Up || mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    scrollBooks(1);
  } else if (swipe == MappedInputManager::SwipeDir::Down || mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    scrollBooks(-1);
  }
}

int ReadingStatsActivity::drawTotals(const int x, const int y, const int width) const {
  const std::pair<const char*, std::string> totals[] = {
      {tr(STR_STATS_TODAY), formatDuration(stats.todaySeconds())},
      {tr(STR_STATS_STREAK), formatDays(stats.streakDays())},
      {tr(STR_STATS_WEEK), formatDuration(stats.weekSeconds())},
      {tr(STR_STATS_TOTAL), formatDuration(stats.totalSeconds())},
  };
  const int labelHeight = renderer.getLineHeight(UI_10_FONT_ID);
  const int rowHeight = labelHeight + renderer.getLineHeight(UI_12_FONT_ID) + SECTION_GAP;
  for (int i = 0; i < 4; i++) {
    const int cellX = x + (i % 2) * width / 2;
    const int cellY = y + (i / 2) * rowHeight;
    renderer.drawText(UI_10_FONT_ID, cellX, cellY, totals[i].first);
    renderer.drawText(UI_12_FONT_ID, cellX, cellY + labelHeight, totals[i].second.c_str(), true, EpdFontFamily::BOLD);
  }
  return y + 2 * rowHeight;
}

int ReadingStatsActivity::drawChart(const int x, const int y, const int width) const {
  const auto& days = stats.lastDays();
  const int baseline = y + CHART_HEIGHT;
  const uint32_t longest = std::max<uint32_t>(1, *std::max_element(days.begin(), days.end()));
  const int slot = width / ReadingStats::CHART_DAYS;
  const time_t now = static_cast<time_t>(readingSessionLog::clockNow());

  renderer.drawLine(x, baseline, x + width, baseline, true);
  for (int i = 0; i < ReadingStats::CHART_DAYS; i++) {
    const int slotX = x + i * slot;
    if (days[i] > 0) {
      const int height = std::max(2, static_cast<int>(static_cast<uint64_t>(days[i]) * CHART_HEIGHT / longest));
      renderer.fillRect(slotX + BAR_GAP / 2, baseline - height, slot - BAR_GAP, height, true);
    }
    struct tm date;
    localtime_r(&now, &date);
    date.tm_mday -= ReadingStats::CHART_DAYS - 1 - i;
    date.tm_hour = 12;  // stays on the same date when summer time starts or ends
    mktime(&date);
    const std::string label = std::to_string(date.tm_mday);
    const int labelX = slotX + (slot - renderer.getTextWidth(SMALL_FONT_ID, label.c_str())) / 2;
    renderer.drawText(SMALL_FONT_ID, labelX, baseline + 4, label.c_str());
  }
  return baseline + 4 + renderer.getLineHeight(SMALL_FONT_ID) + SECTION_GAP;
}

void ReadingStatsActivity::drawBooks(const int x, const int y, const int width, const int bottom) {
  const int titleHeight = renderer.getLineHeight(UI_12_FONT_ID);
  const int rowHeight = titleHeight + renderer.getLineHeight(UI_10_FONT_ID) + BOOK_ROW_PADDING;
  const auto& books = stats.books();
  booksPerPage = std::max(1, (bottom - y) / rowHeight);
  const int end = std::min(static_cast<int>(books.size()), firstBook + booksPerPage);
  for (int i = firstBook; i < end; i++) {
    const BookReadingStats& book = books[i];
    const int rowY = y + (i - firstBook) * rowHeight;
    renderer.drawLine(x, rowY, x + width, rowY, true);
    const std::string title =
        renderer.truncatedText(UI_12_FONT_ID, (book.title.empty() ? book.path : book.title).c_str(), width);
    const bool rtl = BidiUtils::startsWithRtl(title.c_str());
    const int titleX = rtl ? x + width - renderer.getTextWidth(UI_12_FONT_ID, title.c_str()) : x;
    renderer.drawText(UI_12_FONT_ID, titleX, rowY + BOOK_ROW_PADDING / 2, title.c_str());
    renderer.drawText(UI_10_FONT_ID, x, rowY + BOOK_ROW_PADDING / 2 + titleHeight,
                      renderer.truncatedText(UI_10_FONT_ID, bookDetails(book).c_str(), width).c_str());
  }
}

void ReadingStatsActivity::render(RenderLock&&) {
  renderer.clearScreen();
  if (state == State::Loading) {
    GUI.drawPopup(renderer, tr(STR_LOADING_POPUP));
    loadingShown = true;
    return;
  }

  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const Rect header = UITheme::getInstance().getHeaderRect(renderer);
  GUI.drawHeader(renderer, header, tr(STR_READING_STATS));

  const int margin = std::max(16, metrics.contentSidePadding);
  const int x = safe.x + margin;
  const int width = safe.width - margin * 2;
  if (state == State::Unavailable || stats.books().empty()) {
    renderer.drawCenteredText(UI_10_FONT_ID, renderer.getScreenHeight() / 2,
                              state == State::Unavailable ? tr(STR_STATS_NO_CLOCK) : tr(STR_STATS_EMPTY));
  } else {
    int y = header.y + header.height + SECTION_GAP;
    y = drawTotals(x, y, width);
    y = drawChart(x, y, width);
    drawBooks(x, y, width, safe.y + safe.height - metrics.buttonHintsHeight);
  }

  const auto labels = mappedInput.mapLabels(tr(STR_BACK), "", tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}
