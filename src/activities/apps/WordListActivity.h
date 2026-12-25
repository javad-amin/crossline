#pragma once

#include <vector>

#include "activities/UiListActivity.h"
#include "components/OptionPopup.h"
#include "vocabulary/WordList.h"

class WordListActivity final : public UiListActivity {
 public:
  WordListActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);
  void onEnter() override;
  void render(RenderLock&& lock) override;

 private:
  // The first row turns the saving of looked-up words on and off.
  static constexpr int SAVE_ROW = 0;
  static constexpr int FIRST_WORD_ROW = 1;

  std::vector<SavedWord> words;
  std::vector<freeink::ui::ListItem> rowItems;
  OptionPopup popup;

  int listCount() const override { return static_cast<int>(rowItems.size()); }
  const char* headerTitle() const override;
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;
  void onRowLongPress(int index) override;
#if FREEINK_CAP_TOUCH
  bool canSwipeDelete(int index) const override { return index >= FIRST_WORD_ROW && index < listCount(); }
  void swipeDelete(int index) override { confirmDelete(index); }
#endif
  bool handleCustomInput() override;
  bool handleButtons() override;

  void reload();
  void openWord(const SavedWord& word);
  void confirmDelete(int index);
  void showMessage(const char* message);
};
