#include "GamesActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>

#include "../apps/CalculatorActivity.h"
#include "../apps/ClippingsActivity.h"
#include "../apps/NotesActivity.h"
#include "ConnectFourActivity.h"
#include "MinesweeperActivity.h"
#include "SudokuActivity.h"
#include "components/UITheme.h"
#include "components/icons/connect_four_icon.h"
#include "components/icons/minesweeper_icon.h"
#include "components/icons/sudoku_icon.h"
#include "fontIds.h"

const GamesActivity::Item GamesActivity::kApps[] = {
    {"calculator", "Calculator"},
    {"notes", "Notes"},
    {"clippings", nullptr},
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
    const auto& metrics = UITheme::getInstance().getMetrics();
    const Rect header = UITheme::getInstance().getHeaderRect(renderer);
    const int top = header.y + header.height + 8;
    const int rowH = std::max(44, renderer.getLineHeight(UI_12_FONT_ID) + 18);
    const int sectionH = renderer.getLineHeight(UI_10_FONT_ID) + 10;
    const int appCount = static_cast<int>(appItems.size());
    int y = top;
    y += sectionH;
    for (int i = 0; i < appCount; ++i, y += rowH) {
      if (ty >= y && ty < y + rowH) {
        selectedSection = 0;
        selectedIndex = i;
        openSelected();
        return;
      }
    }
    y += 12;
    y += sectionH;
    const int gameCount = static_cast<int>(gameItems.size());
    for (int i = 0; i < gameCount; ++i, y += rowH) {
      if (ty >= y && ty < y + rowH) {
        selectedSection = 1;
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
  const int rowH = std::max(44, renderer.getLineHeight(UI_12_FONT_ID) + 18);
  const int sectionH = renderer.getLineHeight(UI_10_FONT_ID) + 10;
  int y = header.y + header.height + 8;

  // Rounded, bordered rows matching the home list style. Selected rows fill
  // LightGray (as the Lyra menu / home list do); text stays black.
  const int rowRadius = std::max(6, metrics.listRowRadius);
  const int rowBoxH = rowH - 4;
  const int textLineH = renderer.getLineHeight(UI_12_FONT_ID);
  auto drawRow = [&](int rowY, const char* name, bool selected) {
    renderer.fillRoundedRect(rowX, rowY, rowW, rowBoxH, rowRadius, selected ? Color::LightGray : Color::White);
    renderer.drawRoundedRect(rowX, rowY, rowW, rowBoxH, 1, rowRadius, true);
    const int textY = rowY + (rowBoxH - textLineH) / 2;
    renderer.drawText(UI_12_FONT_ID, rowX + 12, textY, name, true);
  };

  // Apps section
  renderer.drawText(UI_10_FONT_ID, rowX, y, tr(STR_APPS), true);
  y += sectionH;
  for (int i = 0; i < static_cast<int>(appItems.size()); ++i) {
    const bool selected = selectedSection == 0 && selectedIndex == i;
    const auto& item = appItem(i);
    const char* name = tr(STR_CLIPPINGS);
    if (std::string(item.id) == "calculator")
      name = tr(STR_CALCULATOR);
    else if (std::string(item.id) == "notes")
      name = tr(STR_NOTES);
    drawRow(y, name, selected);
    y += rowH;
  }

  y += 12;
  // Games section
  renderer.drawText(UI_10_FONT_ID, rowX, y, tr(STR_GAMES), true);
  y += sectionH;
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
    drawRow(y, name, selected);
    y += rowH;
  }

  const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}
