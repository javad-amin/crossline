#pragma once

#include <array>
#include <cstdint>

#include "activities/Activity.h"

class ConnectFourActivity final : public Activity {
 public:
  ConnectFourActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  static constexpr int COLS = 7;
  static constexpr int ROWS = 6;

  enum class Cell : uint8_t { Empty, P1, P2 };
  enum class State : uint8_t { Playing, P1Win, P2Win, Draw };
  enum class Screen : uint8_t { StartMenu, Playing };

  void resetBoard();
  void continueGame();
  void saveProgress() const;
  bool dropInColumn(int col, Cell who);
  bool dropInBoard(std::array<Cell, COLS * ROWS>& b, int col, Cell who) const;
  bool checkWin(const std::array<Cell, COLS * ROWS>& b, Cell who) const;
  bool checkWin(Cell who) const { return checkWin(board, who); }
  bool isFull(const std::array<Cell, COLS * ROWS>& b) const;
  bool isFull() const { return isFull(board); }
  void drawStartMenu() const;
  void drawBoard() const;
  int startMenuTop() const;

  std::array<Cell, COLS * ROWS> board{};
  int cursorCol = COLS / 2;
  State state = State::Playing;
  Screen screen = Screen::Playing;
  Cell current = Cell::P1;
  bool needsRedraw = true;
  bool hasSavedGame = false;
  int startSelection = 0;
};
