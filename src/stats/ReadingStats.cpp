#include "ReadingStats.h"

#include <algorithm>
#include <numeric>

namespace {
constexpr int64_t SECONDS_PER_DAY = 86400;
constexpr uint16_t FULL_PROGRESS_BP = 10000;
// Less reading than this gives a speed that jumps around.
constexpr uint32_t MIN_SPEED_SECONDS = 600;
constexpr uint32_t MIN_SPEED_BP = 100;

int32_t localDay(const int64_t time, const int utcOffsetMinutes) {
  return static_cast<int32_t>((time + utcOffsetMinutes * 60) / SECONDS_PER_DAY);
}
}  // namespace

uint32_t BookReadingStats::secondsLeft() const {
  if (progressBp >= FULL_PROGRESS_BP || forwardSeconds < MIN_SPEED_SECONDS || forwardBp < MIN_SPEED_BP) return 0;
  return static_cast<uint32_t>(static_cast<uint64_t>(FULL_PROGRESS_BP - progressBp) * forwardSeconds / forwardBp);
}

ReadingStats::ReadingStats(const int64_t now, const int utcOffsetMinutes) : today(localDay(now, utcOffsetMinutes)) {}

void ReadingStats::add(const ReadingSessionEntry& session) {
  total += session.seconds;

  const int32_t day = localDay(session.start, session.utcOffsetMinutes);
  const int32_t daysAgo = today - day;
  if (daysAgo >= 0 && daysAgo < CHART_DAYS) daySeconds[CHART_DAYS - 1 - daysAgo] += session.seconds;
  if (readingDays.empty() || readingDays.back() != day) readingDays.push_back(day);

  auto book = std::find_if(bookStats.begin(), bookStats.end(),
                           [&session](const BookReadingStats& stats) { return stats.path == session.path; });
  if (book == bookStats.end()) {
    bookStats.emplace_back();
    book = bookStats.end() - 1;
    book->path = session.path;
  }
  book->seconds += session.seconds;
  if (session.start >= book->lastRead) {
    book->lastRead = session.start;
    book->progressBp = session.endProgressBp;
    if (!session.title.empty()) book->title = session.title;
  }
  if (session.endProgressBp > session.startProgressBp) {
    book->forwardSeconds += session.seconds;
    book->forwardBp += session.endProgressBp - session.startProgressBp;
  }
}

void ReadingStats::finish() {
  std::sort(bookStats.begin(), bookStats.end(),
            [](const BookReadingStats& a, const BookReadingStats& b) { return a.lastRead > b.lastRead; });

  std::sort(readingDays.begin(), readingDays.end());
  readingDays.erase(std::unique(readingDays.begin(), readingDays.end()), readingDays.end());
  const auto readOn = [this](const int32_t day) {
    return std::binary_search(readingDays.begin(), readingDays.end(), day);
  };
  streak = 0;
  int32_t day = readOn(today) ? today : today - 1;
  while (readOn(day)) {
    ++streak;
    --day;
  }
}

uint32_t ReadingStats::weekSeconds() const { return std::accumulate(daySeconds.begin(), daySeconds.end(), 0U); }
