#include "LetterGridActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Utf8.h>

#include <algorithm>
#include <cstdio>
#include <utility>

#include "LetterLabel.h"
#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr int GRID_MARGIN = 12;
constexpr int KEY_GAP = 4;
constexpr int PAGE_BUTTON_HEIGHT = 60;
constexpr int KEY_RADIUS = 8;

// The large reader font has no Arabic, Hebrew or Greek. The UI font has them.
int fontForLetter(const GfxRenderer& renderer, const std::string& letter) {
  const auto* cursor = reinterpret_cast<const unsigned char*>(letter.c_str());
  const auto large = renderer.getFontMap().find(NOTOSANS_18_FONT_ID);
  const bool covered = large != renderer.getFontMap().end() &&
                       large->second.hasCodepoint(utf8NextCodepoint(&cursor), EpdFontFamily::BOLD);
  return covered ? NOTOSANS_18_FONT_ID : UI_12_FONT_ID;
}
}  // namespace

LetterGridActivity::LetterGridActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string title,
                                       std::vector<std::string> letters)
    : Activity("LetterGrid", renderer, mappedInput), title(std::move(title)), letters(std::move(letters)) {}

void LetterGridActivity::onEnter() {
  Activity::onEnter();
  requestUpdate();
}

int LetterGridActivity::pageCount() const {
  return (static_cast<int>(letters.size()) + LetterGridLayout::PAGE_SIZE - 1) / LetterGridLayout::PAGE_SIZE;
}

LetterGridLayout LetterGridActivity::layout() const {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect content = UITheme::getContentArea(renderer);
  const int top = metrics.topPadding + metrics.headerHeight + GRID_MARGIN;
  const int footer = pageCount() > 1 ? PAGE_BUTTON_HEIGHT : 0;
  const int bottom = content.y + content.height - metrics.buttonHintsHeight - GRID_MARGIN - footer;
  const Rect area{content.x + GRID_MARGIN, top, content.width - 2 * GRID_MARGIN, bottom - top};
  const int remaining = static_cast<int>(letters.size()) - page * LetterGridLayout::PAGE_SIZE;
  return LetterGridLayout::forCount(area, std::min(remaining, LetterGridLayout::PAGE_SIZE));
}

void LetterGridActivity::choose(const int index) {
  if (index < 0 || index >= static_cast<int>(letters.size())) return;
  setResult(KeyboardResult{letters[static_cast<size_t>(index)]});
  finish();
}

void LetterGridActivity::moveSelection(const int index) {
  selected = index;
  page = selected / LetterGridLayout::PAGE_SIZE;
  requestUpdate();
}

void LetterGridActivity::turnPage(const int delta) {
  const int next = page + delta;
  if (next < 0 || next >= pageCount()) return;
  moveSelection(next * LetterGridLayout::PAGE_SIZE);
}

void LetterGridActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    ActivityResult result;
    result.isCancelled = true;
    setResult(std::move(result));
    finish();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    choose(selected);
    return;
  }

  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Up || swipe == MappedInputManager::SwipeDir::Down) {
    turnPage(swipe == MappedInputManager::SwipeDir::Up ? 1 : -1);
    return;
  }
  int x = 0;
  int y = 0;
  if (mappedInput.wasScreenTapped(x, y)) {
    const LetterGridLayout grid = layout();
    if (pageCount() > 1 && y >= grid.area.y + grid.area.height) {
      moveSelection((page + 1) % pageCount() * LetterGridLayout::PAGE_SIZE);
      return;
    }
    const int key = grid.hit(x, y);
    if (key >= 0) choose(page * LetterGridLayout::PAGE_SIZE + key);
    return;
  }

  const int count = static_cast<int>(letters.size());
  buttonNavigator.onNext([this, count] { moveSelection(ButtonNavigator::nextIndex(selected, count)); });
  buttonNavigator.onPrevious([this, count] { moveSelection(ButtonNavigator::previousIndex(selected, count)); });
}

void LetterGridActivity::drawKey(const Rect& cell, const std::string& letter, const bool isSelected) const {
  const Rect key{cell.x + KEY_GAP, cell.y + KEY_GAP, cell.width - 2 * KEY_GAP, cell.height - 2 * KEY_GAP};
  if (isSelected) {
    renderer.fillRoundedRect(key.x, key.y, key.width, key.height, KEY_RADIUS, Color::Black);
  } else {
    renderer.drawRoundedRect(key.x, key.y, key.width, key.height, 2, KEY_RADIUS, true);
  }
  const bool isSpace = letter == " ";
  const std::string label = isSpace ? std::string(tr(STR_LIBRARY_SPACE)) : letterLabel(letter);
  const int font = isSpace ? UI_10_FONT_ID : fontForLetter(renderer, letter);
  const int textWidth = renderer.getTextWidth(font, label.c_str(), EpdFontFamily::BOLD);
  renderer.drawText(font, key.x + (key.width - textWidth) / 2, key.y + (key.height - renderer.getLineHeight(font)) / 2,
                    label.c_str(), !isSelected, EpdFontFamily::BOLD);
}

void LetterGridActivity::drawPageButton(const LetterGridLayout& grid) const {
  char label[48];
  snprintf(label, sizeof(label), tr(STR_LIBRARY_MORE_LETTERS), page + 1, pageCount());
  const int top = grid.area.y + grid.area.height + KEY_GAP;
  const int height = PAGE_BUTTON_HEIGHT - KEY_GAP;
  renderer.drawRoundedRect(grid.area.x + KEY_GAP, top, grid.area.width - 2 * KEY_GAP, height, 2, KEY_RADIUS, true);
  const int textWidth = renderer.getTextWidth(UI_12_FONT_ID, label, EpdFontFamily::BOLD);
  renderer.drawText(UI_12_FONT_ID, grid.area.x + (grid.area.width - textWidth) / 2,
                    top + (height - renderer.getLineHeight(UI_12_FONT_ID)) / 2, label, true, EpdFontFamily::BOLD);
}

void LetterGridActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const auto& metrics = UITheme::getInstance().getMetrics();
  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, renderer.getScreenWidth(), metrics.headerHeight}, title.c_str());

  const LetterGridLayout grid = layout();
  const int first = page * LetterGridLayout::PAGE_SIZE;
  for (int i = 0; i < grid.count; i++) {
    const bool isSelected = !mappedInput.hasTouch() && first + i == selected;
    drawKey(grid.cell(i), letters[static_cast<size_t>(first + i)], isSelected);
  }

  if (pageCount() > 1) drawPageButton(grid);

  const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}
