#include "ConnectFourActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include <algorithm>

#include "ConnectFourProgressStore.h"
#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "fontIds.h"

ConnectFourActivity::ConnectFourActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("ConnectFour", renderer, mappedInput) {}

void ConnectFourActivity::onEnter() {
  Activity::onEnter();
  auto& progress = ConnectFourProgressStore::getInstance();
  if (progress.loadFromFile() && progress.hasSavedGame()) {
    hasSavedGame = true;
    for (int i = 0; i < COLS * ROWS; ++i) {
      board[i] = static_cast<Cell>(progress.board()[i]);
    }
    cursorCol = progress.cursorCol();
    state = static_cast<State>(progress.state());
    current = static_cast<Cell>(progress.current());
    screen = Screen::StartMenu;
    startSelection = 0;
  } else {
    hasSavedGame = false;
    screen = Screen::Playing;
    resetBoard();
  }
  needsRedraw = true;
  requestUpdate();
}

void ConnectFourActivity::resetBoard() {
  board.fill(Cell::Empty);
  cursorCol = COLS / 2;
  state = State::Playing;
  current = Cell::P1;
  needsRedraw = true;
}

void ConnectFourActivity::continueGame() {
  auto& progress = ConnectFourProgressStore::getInstance();
  screen = static_cast<Screen>(progress.screen());
  if (screen != Screen::Playing) screen = Screen::Playing;
  needsRedraw = true;
  requestUpdate();
}

void ConnectFourActivity::saveProgress() const {
  std::array<ConnectFourProgressStore::Cell, ConnectFourProgressStore::COLS * ConnectFourProgressStore::ROWS>
      storeBoard{};
  for (int i = 0; i < COLS * ROWS; ++i) {
    storeBoard[i] = static_cast<ConnectFourProgressStore::Cell>(board[i]);
  }
  ConnectFourProgressStore::getInstance().saveGame(static_cast<ConnectFourProgressStore::Screen>(screen), storeBoard,
                                                   cursorCol, static_cast<ConnectFourProgressStore::State>(state),
                                                   static_cast<ConnectFourProgressStore::Cell>(current));
}

int ConnectFourActivity::startMenuTop() const {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int rowHeight = std::max(54, renderer.getLineHeight(UI_12_FONT_ID) + 28);
  const int listHeight = rowHeight * 2;
  const int contentTop = metrics.topPadding + metrics.headerHeight;
  const int contentBottom = renderer.getScreenHeight() - metrics.buttonHintsHeight;
  return contentTop + std::max(0, (contentBottom - contentTop - listHeight) / 2);
}

bool ConnectFourActivity::dropInBoard(std::array<Cell, COLS * ROWS>& b, int col, Cell who) const {
  if (col < 0 || col >= COLS) return false;
  for (int r = ROWS - 1; r >= 0; --r) {
    const int idx = r * COLS + col;
    if (b[idx] == Cell::Empty) {
      b[idx] = who;
      return true;
    }
  }
  return false;
}

bool ConnectFourActivity::dropInColumn(int col, Cell who) { return dropInBoard(board, col, who); }

bool ConnectFourActivity::isFull(const std::array<Cell, COLS * ROWS>& b) const {
  for (int c = 0; c < COLS; ++c) {
    if (b[c] == Cell::Empty) return false;
  }
  return true;
}

bool ConnectFourActivity::checkWin(const std::array<Cell, COLS * ROWS>& b, Cell who) const {
  const auto at = [&](int c, int r) -> Cell {
    if (c < 0 || c >= COLS || r < 0 || r >= ROWS) return Cell::Empty;
    return b[r * COLS + c];
  };
  for (int r = 0; r < ROWS; ++r) {
    for (int c = 0; c < COLS; ++c) {
      if (at(c, r) != who) continue;
      if (at(c + 1, r) == who && at(c + 2, r) == who && at(c + 3, r) == who) return true;
      if (at(c, r + 1) == who && at(c, r + 2) == who && at(c, r + 3) == who) return true;
      if (at(c + 1, r + 1) == who && at(c + 2, r + 2) == who && at(c + 3, r + 3) == who) return true;
      if (at(c + 1, r - 1) == who && at(c + 2, r - 2) == who && at(c + 3, r - 3) == who) return true;
    }
  }
  return false;
}

void ConnectFourActivity::loop() {
  if (screen == Screen::StartMenu) {
    if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
      finish();
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Up) ||
        mappedInput.wasReleased(MappedInputManager::Button::Down)) {
      startSelection = 1 - startSelection;
      needsRedraw = true;
      requestUpdate();
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
      if (startSelection == 0) {
        continueGame();
      } else {
        hasSavedGame = true;
        screen = Screen::Playing;
        resetBoard();
        saveProgress();
        needsRedraw = true;
        requestUpdate();
      }
      return;
    }
    int tx = 0, ty = 0;
    if (mappedInput.wasScreenTapped(tx, ty)) {
      const int rowHeight = std::max(54, renderer.getLineHeight(UI_12_FONT_ID) + 28);
      const int top = startMenuTop();
      const int idx = (ty - top) / rowHeight;
      const int margin = std::max(20, UITheme::getInstance().getMetrics().contentSidePadding);
      if (tx >= margin && tx < renderer.getScreenWidth() - margin && idx >= 0 && idx < 2 && ty >= top) {
        startSelection = idx;
        if (startSelection == 0) {
          continueGame();
        } else {
          hasSavedGame = true;
          screen = Screen::Playing;
          resetBoard();
          saveProgress();
          needsRedraw = true;
          requestUpdate();
        }
      }
    }
    if (needsRedraw) {
      needsRedraw = false;
      requestUpdate();
    }
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    if (hasSavedGame || state == State::Playing) {
      screen = Screen::Playing;
      saveProgress();
      screen = Screen::StartMenu;
      needsRedraw = true;
      requestUpdate();
      return;
    }
    finish();
    return;
  }

  if (state != State::Playing) {
    if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
      resetBoard();
      hasSavedGame = true;
      saveProgress();
      requestUpdate();
    } else if (needsRedraw) {
      needsRedraw = false;
      requestUpdate();
    }
    return;
  }

  bool changed = false;
  auto playMove = [&](int col) {
    if (!dropInColumn(col, current)) return false;
    if (checkWin(current)) {
      state = (current == Cell::P1) ? State::P1Win : State::P2Win;
    } else if (isFull()) {
      state = State::Draw;
    } else {
      current = (current == Cell::P1) ? Cell::P2 : Cell::P1;
    }
    return true;
  };

  if (mappedInput.wasReleased(MappedInputManager::Button::Left)) {
    cursorCol = std::max(0, cursorCol - 1);
    changed = true;
  } else if (mappedInput.wasReleased(MappedInputManager::Button::Right)) {
    cursorCol = std::min(COLS - 1, cursorCol + 1);
    changed = true;
  } else if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    if (playMove(cursorCol)) changed = true;
  }

  int tx = 0, ty = 0;
  if (mappedInput.wasScreenTapped(tx, ty)) {
    const auto& metrics = UITheme::getInstance().getMetrics();
    const int top = metrics.topPadding + metrics.headerHeight + 30;
    const int availW = renderer.getScreenWidth() - 24;
    const int availH = renderer.getScreenHeight() - top - metrics.buttonHintsHeight - 16;
    const int cell = std::max(18, std::min(availW / COLS, availH / (ROWS + 1)));
    const int boardW = cell * COLS;
    const int left = (renderer.getScreenWidth() - boardW) / 2;
    if (tx >= left && tx < left + boardW && ty >= top) {
      const int col = (tx - left) / cell;
      cursorCol = std::clamp(col, 0, COLS - 1);
      if (playMove(cursorCol)) changed = true;
    }
  }

  if (changed) saveProgress();
  if (changed || needsRedraw) {
    needsRedraw = false;
    requestUpdate();
  }
}

void ConnectFourActivity::drawBoard() const {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int top = metrics.topPadding + metrics.headerHeight + 20;
  const int availW = renderer.getScreenWidth() - 32;
  const int availH = renderer.getScreenHeight() - top - metrics.buttonHintsHeight - 24;
  const int lipH = 22;
  const int cell = std::max(20, std::min(availW / COLS, (availH - lipH) / ROWS));
  const int boardW = cell * COLS;
  const int boardH = cell * ROWS;
  const int left = (renderer.getScreenWidth() - boardW) / 2;
  const int lipTop = top;
  const int gridTop = lipTop + lipH;
  const int frame = 4;

  renderer.drawRect(left - frame, lipTop - frame, boardW + frame * 2, boardH + lipH + frame * 2, 2, true);
  renderer.fillRectDither(left, lipTop, boardW, boardH + lipH, Color::LightGray);
  renderer.drawLine(left, gridTop, left + boardW, gridTop, true);

  if (state == State::Playing) {
    const int cx = left + cursorCol * cell + cell / 2;
    const int cy = lipTop + lipH / 2;
    const int r = std::max(5, cell / 2 - 6);
    if (current == Cell::P2) {
      renderer.fillRoundedRect(cx - r, cy - r, r * 2, r * 2, r, Color::Black);
    } else {
      const int ir = std::max(2, r - 4);
      renderer.fillRoundedRect(cx - r, cy - r, r * 2, r * 2, r, Color::LightGray);
      renderer.drawRoundedRect(cx - r, cy - r, r * 2, r * 2, 2, r, true);
      renderer.drawRoundedRect(cx - ir, cy - ir, ir * 2, ir * 2, 1, ir, true);
    }
  } else {
    const int cx = left + cursorCol * cell + cell / 2;
    renderer.fillRoundedRect(cx - 4, lipTop + lipH / 2 - 4, 8, 8, 4, Color::DarkGray);
  }

  for (int r = 0; r < ROWS; ++r) {
    for (int c = 0; c < COLS; ++c) {
      const int x = left + c * cell;
      const int y = gridTop + r * cell;
      const int cx = x + cell / 2;
      const int cy = y + cell / 2;
      const int holeR = std::max(6, cell / 2 - 4);
      const int discR = std::max(5, holeR - 1);

      renderer.fillRoundedRect(cx - holeR, cy - holeR, holeR * 2, holeR * 2, holeR, Color::White);
      renderer.drawRoundedRect(cx - holeR, cy - holeR, holeR * 2, holeR * 2, 1, holeR, true);

      const Cell v = board[r * COLS + c];
      if (v == Cell::P1) {
        const int innerR = std::max(3, discR - 5);
        renderer.fillRoundedRect(cx - discR, cy - discR, discR * 2, discR * 2, discR, Color::LightGray);
        renderer.drawRoundedRect(cx - discR, cy - discR, discR * 2, discR * 2, 3, discR, true);
        renderer.drawRoundedRect(cx - innerR, cy - innerR, innerR * 2, innerR * 2, 2, innerR, true);
      } else if (v == Cell::P2) {
        renderer.fillRoundedRect(cx - discR, cy - discR, discR * 2, discR * 2, discR, Color::Black);
      }
    }
  }

  for (int c = 1; c < COLS; ++c) {
    const int x = left + c * cell;
    renderer.drawLine(x, gridTop, x, gridTop + boardH, true);
  }

  const int statusY = gridTop + boardH + 10;
  if (state == State::P1Win) {
    renderer.drawCenteredText(UI_12_FONT_ID, statusY, tr(STR_CONNECT_FOUR_P1_WINS));
  } else if (state == State::P2Win) {
    renderer.drawCenteredText(UI_12_FONT_ID, statusY, tr(STR_CONNECT_FOUR_P2_WINS));
  } else if (state == State::Draw) {
    renderer.drawCenteredText(UI_12_FONT_ID, statusY, tr(STR_CONNECT_FOUR_DRAW));
  } else {
    renderer.drawCenteredText(UI_10_FONT_ID, statusY,
                              current == Cell::P1 ? tr(STR_CONNECT_FOUR_TURN_P1) : tr(STR_CONNECT_FOUR_TURN_P2));
  }
}

void ConnectFourActivity::drawStartMenu() const {
  const int rowHeight = std::max(54, renderer.getLineHeight(UI_12_FONT_ID) + 28);
  const int top = startMenuTop();
  const char* labels[] = {tr(STR_CONTINUE), tr(STR_NEW_GAME)};
  const int margin = std::max(20, UITheme::getInstance().getMetrics().contentSidePadding);
  for (int i = 0; i < 2; ++i) {
    const int y = top + i * rowHeight;
    const bool selected = startSelection == i;
    if (selected) {
      renderer.fillRect(margin, y, renderer.getScreenWidth() - margin * 2, rowHeight - 4);
    } else {
      renderer.drawRect(margin, y, renderer.getScreenWidth() - margin * 2, rowHeight - 4);
    }
    renderer.drawCenteredText(UI_12_FONT_ID, y + (rowHeight - renderer.getLineHeight(UI_12_FONT_ID)) / 2, labels[i],
                              !selected);
  }
}

void ConnectFourActivity::render(RenderLock&&) {
  needsRedraw = false;
  renderer.clearScreen();
  const auto& metrics = UITheme::getInstance().getMetrics();
  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, renderer.getScreenWidth(), metrics.headerHeight},
                 tr(STR_CONNECT_FOUR));
  if (screen == Screen::StartMenu) {
    drawStartMenu();
  } else {
    drawBoard();
  }
  const char* hint = tr(STR_SELECT);
  if (screen == Screen::Playing && state != State::Playing) hint = tr(STR_NEW_GAME);
  const auto labels = mappedInput.mapLabels(tr(STR_BACK), hint, tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}
