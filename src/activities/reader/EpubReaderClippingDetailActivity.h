#pragma once

#include <string>
#include <vector>

#include "activities/Activity.h"
#include "components/OptionPopup.h"
#include "util/ButtonNavigator.h"

class EpubReaderClippingDetailActivity final : public Activity {
 public:
  EpubReaderClippingDetailActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, size_t clippingIndex);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  bool preventAutoSleep() override { return false; }

 private:
  size_t clippingIndex;
  std::string chapterTitle;
  std::string highlightText;
  std::string noteText;
  std::vector<std::string> highlightLines;
  std::vector<std::string> noteLines;
  int scrollOffset = 0;
  int highlightLinesPerPage = 1;
  bool updateRequired = true;
  OptionPopup actionPopup;
  bool popupActive = false;
  int noteStartLine = 0;
  int noteBoxX = 0, noteBoxY = 0, noteBoxW = 0, noteBoxH = 0;
  int gotoBtnX = 0, gotoBtnY = 0, gotoBtnW = 0, gotoBtnH = 0;
  int deleteBtnX = 0, deleteBtnY = 0, deleteBtnW = 0, deleteBtnH = 0;

  void reload();
  void buildLines();
  void renderScreen();
  void openActions();
  void editNote();
  void goToPassage();
  void deleteClipping();
};
