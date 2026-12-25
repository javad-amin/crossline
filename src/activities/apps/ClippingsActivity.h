#pragma once

#include <string>
#include <vector>

#include "activities/UiListActivity.h"

class ClippingsActivity final : public UiListActivity {
 public:
  struct BookEntry {
    std::string path;
    std::string title;
    std::string author;
    std::string bookType;
    uint16_t count = 0;
  };

  ClippingsActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);
  void onEnter() override;

 private:

  std::vector<BookEntry> books;
  std::vector<freeink::ui::ListItem> rowItems;

  void scanBooks();
  void rebuildRows();
  void openBook(size_t index);

  int listCount() const override;
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;
  const char* headerTitle() const override;
};
