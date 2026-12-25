#pragma once

#include <string>
#include <vector>

#include "LetterGridLayout.h"
#include "activities/Activity.h"
#include "util/ButtonNavigator.h"

// Full-screen keys for the letters that lead to a book. Returns the chosen one
// as a KeyboardResult.
class LetterGridActivity final : public Activity {
 public:
  LetterGridActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string title,
                     std::vector<std::string> letters);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&& lock) override;

 private:
  int pageCount() const;
  LetterGridLayout layout() const;
  void choose(int index);
  void moveSelection(int index);
  void turnPage(int delta);
  void drawPageButton(const LetterGridLayout& grid) const;
  void drawKey(const Rect& cell, const std::string& letter, bool selected) const;

  std::string title;
  std::vector<std::string> letters;
  int page = 0;
  int selected = 0;
  ButtonNavigator buttonNavigator;
};
