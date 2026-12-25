#pragma once

#include <atomic>
#include <string>
#include <utility>

#include "activities/Activity.h"
#include "stats/ReadingStats.h"

// Stats of all books, or of one book if a path is given.
class ReadingStatsActivity final : public Activity {
 public:
  ReadingStatsActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string bookPath = "")
      : Activity("ReadingStats", renderer, mappedInput), bookPath(std::move(bookPath)) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  enum class State { Loading, Ready, Unavailable };

  const std::string bookPath;
  ReadingStats stats;
  State state = State::Loading;
  std::atomic<bool> loadingShown{false};
  int firstBook = 0;
  int booksPerPage = 1;

  void load();
  void scrollBooks(int pages);
  // Both return the y position below what they drew.
  int drawTotals(int x, int y, int width) const;
  int drawChart(int x, int y, int width) const;
  void drawBooks(int x, int y, int width, int bottom);
};
