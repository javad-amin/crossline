#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

// One line of the reading session log.
struct ReadingSessionEntry {
  std::string path;
  std::string title;
  int64_t start = 0;  // Unix time
  uint32_t seconds = 0;
  int utcOffsetMinutes = 0;
  uint16_t startProgressBp = 0;  // whole-book progress, 0..10000
  uint16_t endProgressBp = 0;
};

struct BookReadingStats {
  std::string path;
  std::string title;
  uint32_t seconds = 0;
  int64_t lastRead = 0;
  uint16_t progressBp = 0;
  // Time and progress of the sessions that moved forward, for the reading speed.
  uint32_t forwardSeconds = 0;
  uint32_t forwardBp = 0;

  // Estimated time to finish the book, or 0 without enough reading to tell.
  uint32_t secondsLeft() const;
};

// Totals over the reading session log. A session counts for the local day it started on.
class ReadingStats {
 public:
  static constexpr int CHART_DAYS = 7;

  ReadingStats() = default;
  ReadingStats(int64_t now, int utcOffsetMinutes);

  void add(const ReadingSessionEntry& session);
  // Call after the last session: sorts the books by last read and counts the streak.
  void finish();

  uint32_t todaySeconds() const { return daySeconds.back(); }
  uint32_t weekSeconds() const;
  uint32_t totalSeconds() const { return total; }
  // Days in a row with reading, up to today, or up to yesterday if today has none yet.
  int streakDays() const { return streak; }
  // Oldest first; the last one is today.
  const std::array<uint32_t, CHART_DAYS>& lastDays() const { return daySeconds; }
  const std::vector<BookReadingStats>& books() const { return bookStats; }

 private:
  int32_t today = 0;  // days since 1970, local
  uint32_t total = 0;
  int streak = 0;
  std::array<uint32_t, CHART_DAYS> daySeconds{};
  std::vector<int32_t> readingDays;
  std::vector<BookReadingStats> bookStats;
};
