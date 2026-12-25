#include "GamesActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>

#include "../apps/CalculatorActivity.h"
#include "../apps/ClippingsActivity.h"
#include "../apps/NotesActivity.h"
#include "../apps/ReadingStatsActivity.h"
#include "../apps/WordListActivity.h"
#include "ConnectFourActivity.h"
#include "MinesweeperActivity.h"
#include "SudokuActivity.h"
#include "components/UITheme.h"
#include "components/icons/connect_four_icon.h"
#include "components/icons/minesweeper_icon.h"
#include "components/icons/sudoku_icon.h"
#include "fontIds.h"

namespace {
constexpr int SECTION_GAP = 12;
constexpr int MIN_ROW_GAP = 4;
constexpr int MAX_ROW_GAP = 14;
}  // namespace

const GamesActivity::Item GamesActivity::kApps[] = {
    {"calculator", "Calculator"}, {"notes", "Notes"}, {"clippings", nullptr}, {"words", nullptr}, {"stats", nullptr},
};
const GamesActivity::Item GamesActivity::kGames[] = {
    {"connectfour", nullptr},
    {"minesweeper", nullptr},
    {"sudoku", nullptr},
};

GamesActivity::GamesActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("Games", renderer, mappedInput) {}

void GamesActivity::onEnter() {
  Activity::onEnter();
  rebuildItems();
  requestUpdate();
}

void GamesActivity::rebuildItems() {
  appItems.clear();
  gameItems.clear();
  for (int i = 0; i < kAppCount; ++i) appItems.push_back(i);
  for (int i = 0; i < kGameCount; ++i) gameItems.push_back(i);
  selectedSection = appItems.empty() && !gameItems.empty() ? 1 : 0;
  selectedIndex = 0;
}

GamesActivity::Layout GamesActivity::layout() const {
  UITheme& theme = UITheme::getInstance();
  const Rect header = theme.getHeaderRect(renderer);
  const Rect safe = theme.getScreenSafeArea(renderer, true, false);
  Layout layout{};
  layout.top = header.y + header.height + 8;
  layout.sectionHeight = renderer.getLineHeight(UI_10_FONT_ID) + 10;
  layout.rowHeight = std::max(40, renderer.getLineHeight(UI_12_FONT_ID) + 14);
  // Rows move closer together if the screen is too short for the full gap.
  const int bottom = safe.y + safe.height - theme.getMetrics().buttonHintsHeight;
  const int spare = bottom - layout.top - 2 * layout.sectionHeight - SECTION_GAP - totalVisible() * layout.rowHeight;
  layout.rowGap = std::clamp(spare / std::max(1, totalVisible()), MIN_ROW_GAP, MAX_ROW_GAP);
  return layout;
}

int GamesActivity::sectionTop(const Layout& layout, const int section) const {
  if (section == 0) return layout.top;
  return rowTop(layout, 0, static_cast<int>(appItems.size())) + SECTION_GAP;
}

int GamesActivity::rowTop(const Layout& layout, const int section, const int index) const {
  return sectionTop(layout, section) + layout.sectionHeight + index * (layout.rowHeight + layout.rowGap);
}

int GamesActivity::totalVisible() const { return static_cast<int>(appItems.size() + gameItems.size()); }

void GamesActivity::getSelected(int& section, int& index) const {
  section = selectedSection;
  index = selectedIndex;
}

void GamesActivity::moveSelection(int delta) {
  const int appCount = static_cast<int>(appItems.size());
  const int gameCount = static_cast<int>(gameItems.size());
  int flat = (selectedSection == 0 ? selectedIndex : appCount + selectedIndex);
  const int total = appCount + gameCount;
  if (total <= 0) return;
  flat = std::clamp(flat + delta, 0, total - 1);
  if (flat < appCount) {
    selectedSection = 0;
    selectedIndex = flat;
  } else {
    selectedSection = 1;
    selectedIndex = flat - appCount;
  }
}

const GamesActivity::Item& GamesActivity::appItem(int i) const { return kApps[appItems[i]]; }
const GamesActivity::Item& GamesActivity::gameItem(int i) const { return kGames[gameItems[i]]; }

void GamesActivity::openSelected() {
  if (selectedSection == 0) {
    if (selectedIndex < 0 || selectedIndex >= static_cast<int>(appItems.size())) return;
    const auto& item = appItem(selectedIndex);
    if (std::string(item.id) == "calculator") {
      if (auto a = makeUniqueNoThrow<CalculatorActivity>(renderer, mappedInput))
        startActivityForResult(std::move(a), [this](const ActivityResult&) { requestUpdate(); });
    } else if (std::string(item.id) == "notes") {
      if (auto a = makeUniqueNoThrow<NotesActivity>(renderer, mappedInput))
        startActivityForResult(std::move(a), [this](const ActivityResult&) { requestUpdate(); });
    } else if (std::string(item.id) == "clippings") {
      if (auto a = makeUniqueNoThrow<ClippingsActivity>(renderer, mappedInput))
        startActivityForResult(std::move(a), [this](const ActivityResult&) { requestUpdate(); });
    } else if (std::string(item.id) == "words") {
      if (auto a = makeUniqueNoThrow<WordListActivity>(renderer, mappedInput))
        startActivityForResult(std::move(a), [this](const ActivityResult&) { requestUpdate(); });
    } else if (std::string(item.id) == "stats") {
      if (auto a = makeUniqueNoThrow<ReadingStatsActivity>(renderer, mappedInput))
        startActivityForResult(std::move(a), [this](const ActivityResult&) { requestUpdate(); });
    }
  } else {
    if (selectedIndex < 0 || selectedIndex >= static_cast<int>(gameItems.size())) return;
    const auto& item = gameItem(selectedIndex);
    if (std::string(item.id) == "connectfour") {
      if (auto a = makeUniqueNoThrow<ConnectFourActivity>(renderer, mappedInput))
        startActivityForResult(std::move(a), [this](const ActivityResult&) { requestUpdate(); });
    } else if (std::string(item.id) == "minesweeper") {
      if (auto a = makeUniqueNoThrow<MinesweeperActivity>(renderer, mappedInput))
        startActivityForResult(std::move(a), [this](const ActivityResult&) { requestUpdate(); });
    } else if (std::string(item.id) == "sudoku") {
      if (auto a = makeUniqueNoThrow<SudokuActivity>(renderer, mappedInput))
        startActivityForResult(std::move(a), [this](const ActivityResult&) { requestUpdate(); });
    }
  }
}

void GamesActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    finish();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    moveSelection(-1);
    requestUpdate();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    moveSelection(1);
    requestUpdate();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    openSelected();
    return;
  }
  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Right) {
    finish();
    return;
  }

  int tx = 0, ty = 0;
  if (mappedInput.wasScreenTapped(tx, ty)) {
    const Layout rows = layout();
    const int counts[] = {static_cast<int>(appItems.size()), static_cast<int>(gameItems.size())};
    for (int section = 0; section < 2; ++section) {
      for (int i = 0; i < counts[section]; ++i) {
        const int y = rowTop(rows, section, i);
        if (ty < y || ty >= y + rows.rowHeight) continue;
        selectedSection = section;
        selectedIndex = i;
        openSelected();
        return;
      }
    }
  }
}

void GamesActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);

  const Rect header = UITheme::getInstance().getHeaderRect(renderer);
  GUI.drawHeader(renderer, header, tr(STR_APPS_AND_GAMES));

  const int margin = std::max(16, metrics.contentSidePadding);
  const int rowX = safe.x + margin;
  const int rowW = safe.width - margin * 2;
  const Layout rows = layout();

  // Rounded, bordered rows matching the home list style. Selected rows fill
  // LightGray (as the Lyra menu / home list do); text stays black.
  const int rowRadius = std::max(6, metrics.listRowRadius);
  const int textLineH = renderer.getLineHeight(UI_12_FONT_ID);
  auto drawRow = [&](int rowY, const char* name, bool selected) {
    renderer.fillRoundedRect(rowX, rowY, rowW, rows.rowHeight, rowRadius, selected ? Color::LightGray : Color::White);
    renderer.drawRoundedRect(rowX, rowY, rowW, rows.rowHeight, 1, rowRadius, true);
    const int textY = rowY + (rows.rowHeight - textLineH) / 2;
    renderer.drawText(UI_12_FONT_ID, rowX + 12, textY, name, true);
  };

  // Apps section
  renderer.drawText(UI_10_FONT_ID, rowX, sectionTop(rows, 0), tr(STR_APPS), true);
  for (int i = 0; i < static_cast<int>(appItems.size()); ++i) {
    const bool selected = selectedSection == 0 && selectedIndex == i;
    const auto& item = appItem(i);
    const char* name = tr(STR_CLIPPINGS);
    if (std::string(item.id) == "calculator")
      name = tr(STR_CALCULATOR);
    else if (std::string(item.id) == "notes")
      name = tr(STR_NOTES);
    else if (std::string(item.id) == "words")
      name = tr(STR_MY_WORDS);
    else if (std::string(item.id) == "stats")
      name = tr(STR_READING_STATS);
    drawRow(rowTop(rows, 0, i), name, selected);
  }

  // Games section
  renderer.drawText(UI_10_FONT_ID, rowX, sectionTop(rows, 1), tr(STR_GAMES), true);
  for (int i = 0; i < static_cast<int>(gameItems.size()); ++i) {
    const bool selected = selectedSection == 1 && selectedIndex == i;
    const auto& item = gameItem(i);
    const char* name = item.id;
    if (std::string(item.id) == "connectfour")
      name = tr(STR_CONNECT_FOUR);
    else if (std::string(item.id) == "minesweeper")
      name = tr(STR_MINESWEEPER);
    else if (std::string(item.id) == "sudoku")
      name = tr(STR_SUDOKU);
    drawRow(rowTop(rows, 1, i), name, selected);
  }

  const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}
