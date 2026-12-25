#pragma once

#include <Epub.h>

#include <memory>
#include <string>
#include <vector>

#include "activities/UiListActivity.h"

// Searches the whole book, one chapter per loop, and lists the matches.
// Finishes with a ProgressChangeResult when a match is opened.
class BookSearchActivity final : public UiListActivity {
 public:
  BookSearchActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::shared_ptr<Epub> epub,
                     const std::string& phrase);
  void onEnter() override;
  void loop() override;
  bool preventAutoSleep() override { return !done; }

 private:
  static constexpr size_t MAX_RESULTS = 200;

  struct Result {
    std::string excerpt;
    std::string place;  // chapter and book progress
    int spineIndex;
    uint32_t textOffset;
  };

  int listCount() const override { return static_cast<int>(rowItems.size()); }
  const char* headerTitle() const override { return title.c_str(); }
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;
  void onBackButton() override;

  void searchNextChapter();
  // Moves the new matches to the screen.
  void publish();

  const std::shared_ptr<Epub> epub;
  const std::string foldedPhrase;
  std::vector<Result> found;
  int nextSpineIndex = 0;
  bool done = false;
  unsigned long lastPublishMs = 0;

  // Read by the render task; change them only with the render lock.
  std::vector<Result> results;
  std::vector<freeink::ui::ListItem> rowItems;
  std::string title;
  bool showEmpty = false;
};
