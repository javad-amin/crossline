#include "CoverGridHomeUi.h"

#include <BoardConfig.h>
#include <GfxRenderer.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <utility>

#include "HomeBackground.h"
#include "MappedInputManager.h"
#include "UITheme.h"
#include "fontIds.h"
#include "icons/apps_grid.h"
#include "icons/blocks.h"
#include "icons/book.h"
#include "icons/folder.h"
#include "icons/library.h"
#include "icons/settings2.h"
#include "icons/transfer.h"
#include "util/BookProgress.h"

namespace fui = freeink::ui;
namespace {
constexpr fui::ActionId SELECT = 1;
// Grid cell padding around each cover; also feeds the screen's horizontal
// inset so the cover columns land on the header chrome's inset line.
constexpr int16_t COVER_CELL_INSET = 6;
constexpr int COVER_ROW_EXTRA_HEIGHT = 8;
constexpr int16_t TITLE_ROW_SIDE_INSET = 6;
constexpr int TITLE_ROW_TEXT_PADDING = 14;
constexpr int TITLE_ROW_VPADDING = 2;
constexpr int TITLE_LIST_FONT_ID = UI_10_FONT_ID;
}  // namespace

CoverGridHomeUi::CoverGridHomeUi(GfxRenderer& renderer, const bool titlesOnly)
    : UiAppHost(renderer),
      coverCache(renderer),
      renderer(renderer),
      titlesOnly(titlesOnly),
      titleSlots(std::clamp(SETTINGS.getHomeTitleListBookCount(), 1, MAX_TITLE_BOOKS)) {}

void CoverGridHomeUi::begin(const std::vector<RecentBook>& recent, bool opds, bool continuing) {
  books = &recent;
  hasOpds = opds;
  hasContinueReading = continuing;
  if (titlesOnly) {
    titleSlots = std::clamp(SETTINGS.getHomeTitleListBookCount(), 1, MAX_TITLE_BOOKS);
    background = home_background::load(renderer);
  } else if (!recent.empty()) {
    coverCache.begin();
  }
  resetUi();
  app.on(SELECT, &CoverGridHomeUi::onAction, this);
  app.setScreen(&CoverGridHomeUi::screenFn, this);
  refreshCoverPaths();
  const auto latest = std::find_if(books->begin(), books->end(), [](const RecentBook& book) { return book.latest; });
  progress = -1;
  if (hasContinueReading && !books->empty()) {
    const RecentBook& latestBook = latest != books->end() ? *latest : books->front();
    progress = latestBook.progressLoaded ? latestBook.progressPercent : loadBookProgress(latestBook.path);
  }
  if (progress >= 0) snprintf(progressText, sizeof(progressText), "%d%%", progress);
}

void CoverGridHomeUi::refreshCoverPaths() {
  if (titlesOnly) return;
  coverCache.invalidate();
  for (size_t i = 0; i < books->size() && i < coverPaths.size(); ++i) refreshCoverPath(i);
}

void CoverGridHomeUi::refreshCoverPath(size_t index) {
  if (index >= books->size() || index >= coverPaths.size()) return;
  coverCache.invalidate(index);
  coverPaths[index] =
      thumbHeight > 0 ? UITheme::getCoverThumbPath((*books)[index].coverBmpPath, thumbHeight) : std::string();
}

int CoverGridHomeUi::thumbHeightFor() const { return thumbHeight > 0 ? thumbHeight : THUMB_HEIGHT; }

bool CoverGridHomeUi::takeThumbHeightChanged() { return std::exchange(thumbHeightChanged, false); }

void CoverGridHomeUi::noteThumbHeight(int slotHeight) {
  // One shared height for every slot (hero and grid covers are the same
  // size). The +8 surplus gives the paint clip a little bleed so the art's
  // rightward nudge never exposes the left edge; covers narrower than the
  // 2:3 slot may show a thin sliver at the sides rather than being cropped.
  const int height = std::max(1, slotHeight + 8);
  if (thumbHeight != height) {
    thumbHeight = height;
    thumbHeightChanged = true;
    refreshCoverPaths();
  }
}

void CoverGridHomeUi::onAction(const fui::ActionEvent& event, void* user) {
  auto& self = *static_cast<CoverGridHomeUi*>(user);
  self.pending = event.value;
  self.lastLongPress = event.longPress;
  self.app.clearTapFlash();
}

int CoverGridHomeUi::selectedAction(const MappedInputManager& input) {
  pending = -1;
  lastLongPress = false;
  const auto touch = routeTouch(input, titlesOnly);
  if (touch.event && touch.event.longPress) {
    return pending;
  }
  return touch.snap.touchReleased ? pending : -1;
}

void CoverGridHomeUi::screenFn(UiScreen& screen, void* user) { static_cast<CoverGridHomeUi*>(user)->draw(screen); }

void CoverGridHomeUi::draw(UiScreen& screen) {
  if (background) memcpy(renderer.getFrameBuffer(), background.get(), renderer.getBufferSize());
  coverCache.prepare();
  const auto& theme = screen.theme();
  const auto safe = UITheme::getInstance().getScreenSafeArea(renderer, true);
  // Sides clear the rounded corners like the header, so the grid lines up under it.
  const int corner = BoardConfig::ACTIVE.cornerRadius;
  const auto left = static_cast<int16_t>(std::max(safe.x, corner));
  const auto right = static_cast<int16_t>(std::max(renderer.getScreenWidth() - safe.x - safe.width, corner));
  screen.setContentMarginFromScreen(fui::Insets{static_cast<int16_t>(safe.y), right,
                                                static_cast<int16_t>(renderer.getScreenHeight() - safe.y - safe.height),
                                                left});
  // Horizontal inset sized so the outer cover columns (content x plus the
  // grid's cell inset) sit on the theme's side-padding line: the heading and
  // tabs then align with the clock and battery, which tuck a few px further
  // in (headerStatusInset's optical bias).
  const int16_t hInset = std::max<int16_t>(
      0, static_cast<int16_t>(UITheme::getInstance().getMetrics().headerSidePadding - COVER_CELL_INSET - left));
  // Drop the status band, hero, and grid down: touch boards get a full step
  // (no button-hint band to fit), button boards a modest nudge. The tabs stay
  // put (bottom-anchored below).
  const int16_t topInset =
      BoardConfig::hasTouch() ? static_cast<int16_t>(theme.spaceLg) : static_cast<int16_t>(theme.spaceSm + 4);
  screen.insetContent(fui::Insets{topInset, hInset, theme.spaceSm, hInset});
  const bool landscape = renderer.getScreenWidth() > renderer.getScreenHeight();
  // Reserve the band's slot in the flow (its content draws at a fixed screen
  // position in drawHeaderBand); the slot doubles as padding above the heading.
  screen.takeTop(UITheme::getInstance().getMetrics().batteryBarHeight, theme.spaceSm);
  // Button boards run tighter above the tabs to make room for the top step.
  const int16_t tabGap = BoardConfig::hasTouch() ? theme.spaceSm : static_cast<int16_t>(4);
  const auto& board = BoardConfig::ACTIVE;
  auto tabRect = screen.takeBottom(UITheme::getInstance().getMetrics().coverGridTabBarHeight, tabGap);
  // The board's tab height sits at the bottom of the theme's slot, then its
  // offset lower; the slot itself is unchanged, so the grid keeps its size.
  const auto tabHeight = static_cast<int16_t>(tabRect.height * board.tabBarHeightPct / 100);
  tabRect.y = static_cast<int16_t>(tabRect.y + tabRect.height - tabHeight + board.tabBarOffsetY);
  tabRect.height = tabHeight;
  // The board's share of the row the tabs spread across, centered.
  const auto fitTabWidth = [&board](fui::Rect rect) {
    const auto width = static_cast<int16_t>(rect.width * board.tabBarWidthPct / 100);
    rect.x = static_cast<int16_t>(rect.x + (rect.width - width) / 2);
    rect.width = width;
    return rect;
  };
  if (books->empty()) {
    drawTabs(screen, fitTabWidth(tabRect.inset(fui::Insets{0, COVER_CELL_INSET, 0, COVER_CELL_INSET})));
    drawEmpty(screen);
    drawHeaderBand();
    return;
  }
  if (titlesOnly) {
    drawTitleList(screen);
    tabRect.x = gridBounds.x + grid.cellInset.left;
    tabRect.width = gridBounds.width - grid.cellInset.left - grid.cellInset.right;
    drawTabs(screen, fitTabWidth(tabRect));
    drawHeaderBand();
    return;
  }
  // Hero cover matches the grid covers: the body splits into three equal
  // cover rows (hero + two grid rows), so the featured section is one row
  // tall and every cover on screen shares one size. The metadata floor still
  // applies when the rows would be too short for the hero's text lines.
  const fui::Rect body = screen.body();
  const int rowGap = std::max<int>(4, body.width / 100);
  grid.gap = grid.rowGap = rowGap;
  const int coverRowHeight = std::max(1, (body.height - theme.spaceSm - 2 * rowGap) / 3 + COVER_ROW_EXTRA_HEIGHT);
  const int16_t featuredHeight = std::min<int>(
      body.height, std::max<int>(coverRowHeight, screen.target().lineHeight(theme.bodyText.font) * (landscape ? 1 : 2) +
                                                     screen.target().lineHeight(theme.smallText.font) * 2 + 32));
  drawCurrent(screen, screen.takeTop(featuredHeight, theme.spaceSm), coverRowHeight);
  drawGrid(screen);
  tabRect.x = gridBounds.x + grid.cellInset.left;
  tabRect.width = gridBounds.width - grid.cellInset.left - grid.cellInset.right;
  drawTabs(screen, fitTabWidth(tabRect));
  drawHeaderBand();
}

void CoverGridHomeUi::drawHeaderBand() {
  // The stock full-width band at the theme's topPadding, exactly like every
  // pushed screen's header: the battery/clock hold one position across the
  // whole UI, and the grid is widened to meet them (see the hInset above).
  const ThemeMetrics& metrics = UITheme::getInstance().getMetrics();
  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, renderer.getScreenWidth(), metrics.batteryBarHeight}, nullptr);
}

void CoverGridHomeUi::drawEmpty(UiScreen& screen) {
  const auto& theme = screen.theme();
  const auto body = screen.body();
  auto title = theme.titleText;
  title.bold = true;
  title.align = fui::TextAlign::Center;
  auto message = theme.bodyText;
  message.align = fui::TextAlign::Center;
  constexpr int16_t ICON_SIZE = 32;
  const int16_t titleHeight = screen.target().lineHeight(title.font);
  const int16_t messageHeight = screen.target().lineHeight(message.font);
  const int16_t contentHeight = ICON_SIZE + theme.spaceLg + titleHeight + theme.spaceSm + messageHeight;
  int16_t y = body.y + std::max(0, (body.height - contentHeight) / 2);
  renderer.drawIcon(BookIcon, body.x + (body.width - ICON_SIZE) / 2, y, ICON_SIZE);
  y += ICON_SIZE + theme.spaceLg;
  screen.target().text(fui::Rect{body.x, y, body.width, titleHeight}, tr(STR_NO_OPEN_BOOK), title);
  y += titleHeight + theme.spaceSm;
  screen.target().text(fui::Rect{body.x, y, body.width, messageHeight}, tr(STR_START_READING), message);
}

void CoverGridHomeUi::drawCurrent(UiScreen& screen, fui::Rect rect, const int coverRowHeight) {
  const auto& theme = screen.theme();
  const auto& book = books->front();
  card.title = book.title.c_str();
  card.author = book.author.empty() ? nullptr : book.author.c_str();
  card.meta = nullptr;
  card.progressLabel = progress >= 0 ? progressText : nullptr;
  card.centerTextOnCover = true;
  card.progress = std::max(0, progress);
  card.progressMax = progress >= 0 ? 100 : 0;
  card.action = SELECT;
  // The featured card's selected state is a slim accent bar drawn after the
  // card (see below), not a bookCard indicator: every ring/outline treatment
  // tried here either overwhelmed the large cover or made the heading above
  // read as misaligned.
  card.state = fui::StateNormal;
  card.styles = theme.listRow;
  card.styles.selected.background = fui::Paint::dither(fui::Color::LightGray);
  // The grid thumbs' selection ring draws with this border: gray like Lyra's
  // selection box, not solid black.
  card.styles.selected.border = fui::Paint::dither(fui::Color::LightGray);
  card.styles.selected.foreground = fui::Paint::solid(fui::Color::Black);
  card.styles.selected.radius = theme.listRowRadius;
  card.styles.active = card.styles.selected;
  card.titleText = theme.bodyText;
  card.titleText.maxLines = renderer.getScreenWidth() > renderer.getScreenHeight() ? 1 : 2;
  card.authorText = theme.smallText;
  card.progressText = theme.smallText;
  card.progressHeight = 6;
  card.padding = fui::Insets{6, 6, 6, 6};
  card.gap = theme.spaceLg + theme.spaceSm;
  // Fit the shared 2:3 cover box within both the row and a grid column. No
  // gap reserve: the cell insets already keep adjacent covers apart, and the
  // SpaceBetween layout absorbs whatever slack remains.
  const int maxCoverWidth = rect.width / GRID_COLUMNS - 2 * COVER_CELL_INSET;
  card.coverSize.height = std::max(1, std::min(std::min<int>(rect.height, coverRowHeight) - 12, maxCoverWidth * 3 / 2));
  card.coverSize.width = std::max(1, card.coverSize.height * 2 / 3);
  noteThumbHeight(card.coverSize.height);
  gridBounds = layoutGrid(screen.body());
  rect.x = gridBounds.x;
  rect.width = gridBounds.width;
  card.coverPainterUserData = this;
  card.coverPainter = [](fui::DrawTarget& target, fui::Rect cover, const fui::BookCardProps&, void* user) {
    return static_cast<CoverGridHomeUi*>(user)->paintFramedCover(target, cover, 0);
  };
  fui::bookCard(screen.frame(), rect, card);

  if (selected == 0 && !BoardConfig::hasTouch()) {
    // Button boards only: a vertical accent bar left of the card, cover-height
    // and vertically centered on it, marks the featured card as the button
    // cursor without framing the cover. Touch boards tap directly and need no
    // cursor on the hero card.
    const int16_t barH = card.coverSize.height;
    screen.target().fill(
        fui::Rect{static_cast<int16_t>(rect.x - 5), static_cast<int16_t>(rect.y + (rect.height - barH) / 2), 3, barH},
        fui::Paint::dither(fui::Color::LightGray));
  }
}

fui::Rect CoverGridHomeUi::layoutGrid(fui::Rect rect) {
  // Exactly the hero's box: the three-equal-rows split in draw() already
  // guarantees it fits, and sharing the size keeps one cached thumb per book.
  grid.cellInset = fui::Insets{COVER_CELL_INSET, COVER_CELL_INSET, COVER_CELL_INSET, COVER_CELL_INSET};
  grid.coverSize = card.coverSize;
  grid.rowHeight = grid.coverSize.height + 12;
  // Full content width: the SpaceBetween column layout pins the outer covers
  // to the rect edges, so the grid reaches the chrome's inset line instead of
  // centering at its natural width.
  rect.height = GRID_ROWS * grid.rowHeight + (GRID_ROWS - 1) * grid.rowGap;
  return rect;
}

void CoverGridHomeUi::drawGrid(UiScreen& screen) {
  const auto rect = gridBounds;
  grid.count = books->size() > 1 ? books->size() - 1 : 0;
  grid.columns = GRID_COLUMNS;
  grid.columnLayout = fui::CoverGridColumnLayout::SpaceBetween;
  grid.action = SELECT;
  grid.inputMask = fui::InputTouch;
  grid.selectedIndex = selected > 0 && selected < static_cast<int>(books->size()) ? selected - 1 : -1;
  // Same thick cover ring as the featured card; the dithered Cell background
  // was easy to miss behind a dark cover.
  grid.selectionIndicator = fui::CoverGridSelectionIndicator::CoverFrame;
  // Thick dithered ring sized for the small thumbs: 6px outside the cover,
  // 2px over its edge.
  grid.selectedCoverFrameGap = 6;
  grid.selectedCoverFrameWidth = 8;
  grid.cellStyles = card.styles;
  grid.labelHeight = 0;
  grid.labelGap = 0;
  grid.scrollIndicator = false;
  grid.itemProvider = [](uint16_t index, void*) { return fui::coverGridItem(nullptr, index + 1); };
  grid.coverPainterUserData = this;
  grid.coverPainter = [](fui::DrawTarget& target, fui::Rect cover, const fui::CoverGridItem&, uint16_t index,
                         void* user) {
    return static_cast<CoverGridHomeUi*>(user)->paintFramedCover(target, cover, index + 1);
  };
  fui::coverGrid(screen.frame(), rect, grid);
}

void CoverGridHomeUi::drawTitleList(UiScreen& screen) {
  const auto& theme = screen.theme();
  const fui::Rect body = screen.body();
  const bool landscape = renderer.getScreenWidth() > renderer.getScreenHeight();
  // Rows are always sized for the maximum, so fewer books leave the top of the screen empty
  // (allowing the home background to show), matching perf behavior.
  const int columns = landscape ? 2 : 1;
  const int rows = (MAX_TITLE_BOOKS + columns - 1) / columns;
  constexpr int gap = 2;
  grid.cellInset = fui::Insets{0, TITLE_ROW_SIDE_INSET, 0, TITLE_ROW_SIDE_INSET};
  grid.gap = grid.rowGap = gap;
  grid.rowHeight = static_cast<int16_t>(std::max(1, (body.height - (rows - 1) * gap) / rows));
  const int cellWidth = (body.width - (columns - 1) * gap) / columns;
  grid.coverSize.width = static_cast<int16_t>(std::max(1, cellWidth - 2 * TITLE_ROW_SIDE_INSET));
  grid.coverSize.height = grid.rowHeight;
  rowRadius = theme.listRowRadius;

  grid.count = static_cast<uint16_t>(std::min<size_t>(books->size(), static_cast<size_t>(titleSlots)));
  // Latest book sits on the bottom row, so anchor a short list to the bottom.
  const int emptyRows = rows - (static_cast<int>(grid.count) + columns - 1) / columns;
  gridBounds = body;
  gridBounds.y = static_cast<int16_t>(gridBounds.y + emptyRows * (grid.rowHeight + gap));
  gridBounds.height = static_cast<int16_t>(gridBounds.height - emptyRows * (grid.rowHeight + gap));

  grid.columns = static_cast<uint8_t>(columns);
  grid.columnLayout = fui::CoverGridColumnLayout::EqualWidth;
  grid.action = SELECT;
  grid.inputMask = static_cast<uint16_t>(fui::InputTouch | fui::InputLongPress);
  // Selection is painted per row so it matches the settings list highlight.
  grid.selectedIndex = -1;
  grid.selectionIndicator = fui::CoverGridSelectionIndicator::Cell;
  grid.cellStyles = fui::defaultListRowStyles();
  if (background) grid.cellStyles.normal.background = fui::Paint::none();
  grid.cellStyles.selected = grid.cellStyles.normal;
  grid.cellStyles.active = grid.cellStyles.normal;
  grid.labelHeight = 0;
  grid.labelGap = 0;
  grid.scrollIndicator = false;
  grid.itemProviderUserData = this;
  grid.itemProvider = [](uint16_t index, void* user) {
    return fui::coverGridItem(nullptr, static_cast<CoverGridHomeUi*>(user)->grid.count - 1 - index);
  };
  grid.coverPainterUserData = this;
  grid.coverPainter = [](fui::DrawTarget& target, fui::Rect row, const fui::CoverGridItem& item, uint16_t, void* user) {
    return static_cast<CoverGridHomeUi*>(user)->paintTitleRow(target, row, item.actionValue);
  };
  fui::coverGrid(screen.frame(), gridBounds, grid);
}

bool CoverGridHomeUi::paintTitleRow(fui::DrawTarget& target, fui::Rect rect, const size_t index) {
  if (index >= books->size()) return false;
  const auto& book = (*books)[index];
  const char* title = book.title.c_str();
  if (book.title.empty()) {
    const size_t slash = book.path.find_last_of('/');
    title = book.path.c_str() + (slash == std::string::npos ? 0 : slash + 1);
  }
  const bool latest = book.latest;
  target.fill(rect,
              static_cast<int>(index) == selected ? fui::Paint::dither(fui::Color::LightGray)
                                                  : fui::Paint::solid(fui::Color::White),
              rowRadius);
  if (latest) target.stroke(rect, fui::Paint::solid(fui::Color::Black), 1, rowRadius);

  const auto style = latest ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;
  const int lineHeight = std::max(1, renderer.getLineHeight(TITLE_LIST_FONT_ID));
  constexpr int PIN_ICON_SIZE = 14;

  char progressLabel[12] = {};
  int progressWidth = 0;
  const bool showProgress = book.progressLoaded && book.progressPercent >= 0;
  if (showProgress) {
    snprintf(progressLabel, sizeof(progressLabel), "%d%%", std::clamp(book.progressPercent, 0, 100));
    progressWidth = renderer.getTextAdvanceX(TITLE_LIST_FONT_ID, progressLabel, EpdFontFamily::REGULAR) + 8;
  }

  const int pinPadding = book.pinned ? PIN_ICON_SIZE + 6 : 0;
  const int textMaxWidth = std::max(1, rect.width - 2 * TITLE_ROW_TEXT_PADDING - progressWidth - pinPadding);
  const int maxLines = std::clamp((rect.height - 2 * TITLE_ROW_VPADDING) / lineHeight, 1, 3);
  const auto lines = renderer.wrappedText(TITLE_LIST_FONT_ID, title, textMaxWidth, maxLines, style);
  int y = rect.y + (rect.height - lineHeight * static_cast<int>(lines.size())) / 2;
  for (const auto& line : lines) {
    renderer.drawText(TITLE_LIST_FONT_ID, rect.x + TITLE_ROW_TEXT_PADDING, y, line.c_str(), true, style);
    y += lineHeight;
  }
  if (showProgress) {
    const int iconSpace = pinPadding;
    const int progressX = rect.x + rect.width - TITLE_ROW_TEXT_PADDING - iconSpace -
                          renderer.getTextAdvanceX(TITLE_LIST_FONT_ID, progressLabel, EpdFontFamily::REGULAR);
    const int progressY = rect.y + (rect.height - lineHeight) / 2;
    renderer.drawText(TITLE_LIST_FONT_ID, progressX, progressY, progressLabel, true, EpdFontFamily::REGULAR);
  }
  if (book.pinned) {
    const int16_t iconX = static_cast<int16_t>(rect.x + rect.width - TITLE_ROW_TEXT_PADDING - PIN_ICON_SIZE);
    const int16_t iconY = static_cast<int16_t>(rect.y + (rect.height - PIN_ICON_SIZE) / 2);
    const auto pinInk = fui::Paint::solid(fui::Color::Black);
    target.fill(fui::Rect{static_cast<int16_t>(iconX + 3), iconY, 8, 3}, pinInk, 1);
    target.line(fui::Point{static_cast<int16_t>(iconX + 4), static_cast<int16_t>(iconY + 3)},
                fui::Point{static_cast<int16_t>(iconX + 10), static_cast<int16_t>(iconY + 9)}, 2, pinInk);
    target.line(fui::Point{static_cast<int16_t>(iconX + 10), static_cast<int16_t>(iconY + 9)},
                fui::Point{static_cast<int16_t>(iconX + 4), static_cast<int16_t>(iconY + 14)}, 2, pinInk);
  }
  return true;
}

void CoverGridHomeUi::drawTabs(UiScreen& screen, fui::Rect rect) {
  // Menu indices: Apps/Games is the last tab icon.
  // no slot:   [Browse, Library, Transfer, Settings, Games]
  // with slot: [Browse, Library, Slot,     Transfer, Settings, Games]
  static const uint8_t* ICONS_WITH_SLOT[] = {FolderIcon,   LibraryIcon,   BlocksIcon,
                                             TransferIcon, Settings2Icon, AppsGridIcon};
  static const uint8_t* ICONS_NO_SLOT[] = {FolderIcon, LibraryIcon, TransferIcon, Settings2Icon, AppsGridIcon};
  static constexpr int MENU_WITH_SLOT[] = {0, 1, 2, 3, 4, 5};
  static constexpr int MENU_NO_SLOT[] = {0, 1, 2, 3, 4};
  const bool withSlot = hasOpds;
  const int count = withSlot ? 6 : 5;
  const int* menuIndices = withSlot ? MENU_WITH_SLOT : MENU_NO_SLOT;
  const uint8_t* const* icons = withSlot ? &ICONS_WITH_SLOT[0] : &ICONS_NO_SLOT[0];
  const int base = static_cast<int>(books->size());
  for (int i = 0; i < count; ++i) {
    auto& tab = tabItems[i];
    tab.value = base + menuIndices[i];
    tab.selected = selected == tab.value;
    tab.label = nullptr;
  }
  tabs.tabs = tabItems.data();
  tabs.count = count;
  tabs.layout = fui::TabBarLayout::SpaceBetween;
  tabs.action = SELECT;
  tabs.inputMask = fui::InputTouch;
  tabs.iconSize = 32;
  tabs.iconPainterUserData = this;
  tabs.iconPainter = [](fui::DrawTarget&, fui::Rect iconRect, const fui::TabItem& tab, uint8_t, void* user) {
    const auto& self = *static_cast<CoverGridHomeUi*>(user);
    static const uint8_t* ICONS_WITH_SLOT[] = {FolderIcon,   LibraryIcon,   BlocksIcon,
                                               TransferIcon, Settings2Icon, AppsGridIcon};
    static const uint8_t* ICONS_NO_SLOT[] = {FolderIcon, LibraryIcon, TransferIcon, Settings2Icon, AppsGridIcon};
    static constexpr int MENU_WITH_SLOT[] = {0, 1, 2, 3, 4, 5};
    static constexpr int MENU_NO_SLOT[] = {0, 1, 2, 3, 4};
    const bool withSlot = self.hasOpds;
    const int count = withSlot ? 6 : 5;
    const int* menuIndices = withSlot ? MENU_WITH_SLOT : MENU_NO_SLOT;
    const uint8_t* const* icons = withSlot ? &ICONS_WITH_SLOT[0] : &ICONS_NO_SLOT[0];
    const int menuIndex = tab.value - static_cast<int>(self.books->size());
    for (int i = 0; i < count; ++i) {
      if (menuIndices[i] == menuIndex) {
        self.renderer.drawIcon(icons[i], iconRect.x, iconRect.y, iconRect.width);
        break;
      }
    }
    return true;
  };
  // No pill fill; the underline marks the selected tab.
  tabs.tabStyles.explicitlySet = true;
  tabs.selectedUnderline = 2;
  tabs.distributedSlotWidth = 0;
  fui::tabBar(screen.frame(), rect, tabs);
}

bool CoverGridHomeUi::paintFramedCover(fui::DrawTarget& target, fui::Rect rect, size_t index) {
  constexpr int16_t SHADOW_OFFSET = 2;
  const auto ink = fui::Paint::solid(fui::Color::Black);
  target.fill(fui::Rect{rect.right(), static_cast<int16_t>(rect.y + SHADOW_OFFSET), SHADOW_OFFSET, rect.height}, ink);
  target.fill(fui::Rect{static_cast<int16_t>(rect.x + SHADOW_OFFSET), rect.bottom(), rect.width, SHADOW_OFFSET}, ink);
  // The false spine draws inside the cover paint (HomeCoverCache), glued to
  // the art's left edge, so it stays aligned whatever each cover's margin is.
  const bool drawn = index < coverPaths.size() && coverCache.paint(rect, index, coverPaths[index]);
  return drawn;
}
