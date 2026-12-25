#include <ReadingStats.h>
#include <gtest/gtest.h>

namespace {
constexpr int64_t DAY = 86400;
constexpr int64_t NOON = 20000 * DAY + DAY / 2;  // noon UTC today

ReadingSessionEntry session(const int64_t start, const uint32_t seconds, const char* path = "/a.epub",
                            const uint16_t from = 0, const uint16_t to = 0) {
  ReadingSessionEntry entry;
  entry.path = path;
  entry.title = path;
  entry.start = start;
  entry.seconds = seconds;
  entry.startProgressBp = from;
  entry.endProgressBp = to;
  return entry;
}
}  // namespace

TEST(ReadingStats, EmptyLog) {
  ReadingStats stats(NOON, 0);
  stats.finish();
  EXPECT_EQ(stats.totalSeconds(), 0u);
  EXPECT_EQ(stats.streakDays(), 0);
  EXPECT_TRUE(stats.books().empty());
}

TEST(ReadingStats, SumsTodayWeekAndTotal) {
  ReadingStats stats(NOON, 0);
  stats.add(session(NOON - 10 * DAY, 1000));
  stats.add(session(NOON - 6 * DAY, 200));
  stats.add(session(NOON - DAY, 30));
  stats.add(session(NOON - 60, 4));
  stats.add(session(NOON - 30, 5));
  stats.finish();
  EXPECT_EQ(stats.todaySeconds(), 9u);
  EXPECT_EQ(stats.weekSeconds(), 239u);
  EXPECT_EQ(stats.totalSeconds(), 1239u);
  EXPECT_EQ(stats.lastDays()[0], 200u);
  EXPECT_EQ(stats.lastDays()[5], 30u);
}

TEST(ReadingStats, UsesLocalDays) {
  // 23:30 UTC yesterday is already today at UTC+1.
  const int64_t lateEvening = 20000 * DAY - 1800;
  ReadingStats stats(NOON, 60);
  ReadingSessionEntry entry = session(lateEvening, 60);
  entry.utcOffsetMinutes = 60;
  stats.add(entry);
  stats.finish();
  EXPECT_EQ(stats.todaySeconds(), 60u);
}

TEST(ReadingStats, StreakCountsDaysInARow) {
  ReadingStats stats(NOON, 0);
  for (const int daysAgo : {5, 3, 2, 1, 0}) stats.add(session(NOON - daysAgo * DAY, 60));
  stats.finish();
  EXPECT_EQ(stats.streakDays(), 4);
}

TEST(ReadingStats, StreakSurvivesUntilTodayIsOver) {
  ReadingStats yesterday(NOON, 0);
  yesterday.add(session(NOON - 2 * DAY, 60));
  yesterday.add(session(NOON - DAY, 60));
  yesterday.finish();
  EXPECT_EQ(yesterday.streakDays(), 2);

  ReadingStats broken(NOON, 0);
  broken.add(session(NOON - 2 * DAY, 60));
  broken.finish();
  EXPECT_EQ(broken.streakDays(), 0);
}

TEST(ReadingStats, GroupsByBookAndSortsByLastRead) {
  ReadingStats stats(NOON, 0);
  stats.add(session(NOON - 300, 60, "/a.epub", 0, 1000));
  stats.add(session(NOON - 200, 60, "/b.epub", 0, 500));
  stats.add(session(NOON - 100, 60, "/a.epub", 1000, 2000));
  stats.finish();
  ASSERT_EQ(stats.books().size(), 2u);
  EXPECT_EQ(stats.books()[0].path, "/a.epub");
  EXPECT_EQ(stats.books()[0].seconds, 120u);
  EXPECT_EQ(stats.books()[0].progressBp, 2000);
}

TEST(ReadingStats, EstimatesTimeLeft) {
  ReadingStats stats(NOON, 0);
  stats.add(session(NOON - 9000, 3600, "/a.epub", 0, 2500));
  stats.add(session(NOON - 100, 60, "/short.epub", 0, 50));
  stats.add(session(NOON - 50, 3600, "/done.epub", 5000, 10000));
  stats.finish();
  for (const auto& book : stats.books()) {
    EXPECT_EQ(book.secondsLeft(), book.path == "/a.epub" ? 10800u : 0u) << book.path;
  }
}
