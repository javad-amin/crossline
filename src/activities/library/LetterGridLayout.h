#pragma once

#include <algorithm>

#include "components/themes/BaseTheme.h"

// Geometry of the letter grid: the fewer the letters, the larger the keys.
struct LetterGridLayout {
  static constexpr int MAX_COLUMNS = 6;
  static constexpr int MAX_ROWS = 7;
  static constexpr int PAGE_SIZE = MAX_COLUMNS * MAX_ROWS;

  Rect area;
  int count;  // keys on this page
  int columns;
  int cellWidth;
  int cellHeight;

  static LetterGridLayout forCount(const Rect& area, const int count) {
    int columns = MAX_COLUMNS;
    if (count <= 4) {
      columns = 2;
    } else if (count <= 12) {
      columns = 3;
    } else if (count <= 20) {
      columns = 4;
    } else if (count <= 30) {
      columns = 5;
    }
    if (area.width > area.height) columns = std::min(columns * 2, std::max(count, 1));
    const int rows = std::max(1, (count + columns - 1) / columns);
    const int cellWidth = area.width / columns;
    const int cellHeight = std::min(area.height / rows, cellWidth * 5 / 4);
    return {area, count, columns, cellWidth, cellHeight};
  }

  Rect cell(const int index) const {
    return Rect{area.x + index % columns * cellWidth, area.y + index / columns * cellHeight, cellWidth, cellHeight};
  }

  // Key under a point, or -1.
  int hit(const int x, const int y) const {
    if (x < area.x || y < area.y) return -1;
    const int column = (x - area.x) / cellWidth;
    const int index = (y - area.y) / cellHeight * columns + column;
    return column < columns && index < count ? index : -1;
  }
};
