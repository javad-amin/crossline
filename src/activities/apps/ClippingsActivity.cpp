#include "ClippingsActivity.h"

#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>
#include <Serialization.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <utility>

#include "ClippingStore.h"
#include "activities/reader/EpubReaderClippingListActivity.h"
#include "clippings/ClippingExport.h"
#include "components/UITheme.h"
#include "components/UiAppHelpers.h"
#include "fontIds.h"

namespace fui = freeink::ui;

namespace {
constexpr char CLIPPINGS_DIR[] = "/.crosspoint/clippings";
// The export row comes before the books.
constexpr int EXPORT_ROW = 0;
constexpr int FIRST_BOOK_ROW = 1;

bool endsWith(const std::string& s, const char* suffix) {
  const size_t n = std::strlen(suffix);
  return s.size() >= n && s.compare(s.size() - n, n, suffix) == 0;
}

bool readBookEntry(const std::string& path, ClippingsActivity::BookEntry& out) {
  HalFile f;
  if (!Storage.openFileForRead("CLIP", path, f)) return false;
  uint8_t version = 0;
  uint16_t count = 0;
  std::string title, author, storedPath;
  if (!serialization::tryReadPod(f, version) || version < 1 || version > 5 || !serialization::tryReadPod(f, count) ||
      !serialization::tryReadString(f, title, 4096) || !serialization::tryReadString(f, author, 4096) ||
      !serialization::tryReadString(f, storedPath, 4096)) {
    return false;
  }
  if (count == 0) return false;
  out.path = storedPath;
  out.title = title.empty() ? storedPath : title;
  out.author = author;
  out.count = count;
  // parse book type from filename: <type>_<hash>.bin
  const auto slash = path.find_last_of('/');
  const std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
  const auto us = name.find('_');
  out.bookType = us == std::string::npos ? std::string("epub") : name.substr(0, us);
  return !out.path.empty();
}
}  // namespace

ClippingsActivity::ClippingsActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("Clippings", renderer, mappedInput) {}

void ClippingsActivity::onEnter() {
  UiListActivity::onEnter();
  scanBooks();
  rebuildRows();
}

void ClippingsActivity::scanBooks() {
  books.clear();
  HalFile dir = Storage.open(CLIPPINGS_DIR);
  if (!dir || !dir.isDirectory()) return;
  char name[256];
  for (auto entry = dir.openNextFile(); entry; entry = dir.openNextFile()) {
    if (entry.isDirectory()) continue;
    const size_t len = entry.getName(name, sizeof(name));
    if (len == 0 || len >= sizeof(name)) continue;
    const std::string fname = name;
    if (!endsWith(fname, ".bin")) continue;
    if (endsWith(fname, ".bak") || endsWith(fname, ".tmp") || endsWith(fname, ".deleted") ||
        endsWith(fname, ".migrate.bak"))
      continue;
    BookEntry b;
    std::string fullPath = std::string(CLIPPINGS_DIR) + "/" + fname;
    if (readBookEntry(fullPath, b)) {
      books.push_back(std::move(b));
    }
  }
  std::sort(books.begin(), books.end(), [](const BookEntry& a, const BookEntry& b) { return a.title < b.title; });
}

void ClippingsActivity::rebuildRows() {
  rowItems.clear();
  if (books.empty()) return;
  rowItems.reserve(books.size() + FIRST_BOOK_ROW);
  freeink::ui::ListItem exportItem;
  exportItem.label = tr(STR_EXPORT_CLIPPINGS);
  exportItem.subtitle = tr(STR_EXPORT_CLIPPINGS_HINT);
  exportItem.actionValue = EXPORT_ROW;
  rowItems.push_back(exportItem);
  for (size_t i = 0; i < books.size(); ++i) {
    freeink::ui::ListItem item;
    item.label = books[i].title.c_str();
    item.subtitle = books[i].author.empty() ? nullptr : books[i].author.c_str();
    item.actionValue = static_cast<int16_t>(i + FIRST_BOOK_ROW);
    rowItems.push_back(item);
  }
}

int ClippingsActivity::listCount() const { return static_cast<int>(rowItems.size()); }
const char* ClippingsActivity::headerTitle() const { return tr(STR_CLIPPINGS); }

void ClippingsActivity::activateIndex(int index) {
  if (popup.isActive() || index < 0 || index >= listCount()) return;
  if (index == EXPORT_ROW) {
    app.clearTapFlash();
    exportAll();
    return;
  }
  openBook(static_cast<size_t>(index - FIRST_BOOK_ROW));
}

void ClippingsActivity::exportAll() {
  {
    RenderLock lock(*this);
    GUI.drawPopup(renderer, tr(STR_LOADING_POPUP));
  }
  int exported = 0;
  std::set<std::string> usedPaths;
  for (const BookEntry& book : books) {
    if (CLIPPINGS.loadForBook(book.path, book.title, book.author, book.bookType) &&
        clippingExport::writeBook(CLIPPINGS, clippingExport::pathForBook(book.title, book.author, usedPaths))) {
      ++exported;
    }
    CLIPPINGS.unload();
  }

  const int total = static_cast<int>(books.size());
  char message[96];
  if (exported == total) {
    snprintf(message, sizeof(message), tr(STR_EXPORT_CLIPPINGS_DONE), exported);
  } else {
    snprintf(message, sizeof(message), tr(STR_EXPORT_CLIPPINGS_FAILED), exported, total);
  }
  const char* options[] = {tr(STR_OK_BUTTON)};
  popup.showMessage(tr(STR_EXPORT_CLIPPINGS), message, options, 1, 0, [this](int) { requestUpdate(); });
  requestUpdate();
}

bool ClippingsActivity::handleCustomInput() {
  return popup.handleInput(mappedInput, [this] { requestUpdate(); });
}

void ClippingsActivity::render(RenderLock&& lock) {
  if (popup.processRender(renderer, mappedInput)) return;
  UiListActivity::render(std::move(lock));
}

void ClippingsActivity::openBook(size_t index) {
  const auto& b = books[index];
  if (!CLIPPINGS.loadForBook(b.path, b.title, b.author, b.bookType)) {
    LOG_ERR("CLIP", "Failed to load clippings for %s", b.path.c_str());
    requestUpdate();
    return;
  }
  auto list = makeUniqueNoThrow<EpubReaderClippingListActivity>(renderer, mappedInput);
  if (!list) return;
  const std::string bookPath = b.path;
  startActivityForResult(std::move(list), [this, bookPath](const ActivityResult& result) {
    if (!result.isCancelled) {
      if (const auto* progress = std::get_if<ProgressChangeResult>(&result.data)) {
        activityManager.goToReaderAtProgress(bookPath, *progress);
        return;
      }
    }
    CLIPPINGS.unload();
    scanBooks();
    rebuildRows();
    requestUpdate();
  });
}

void ClippingsActivity::buildScreen(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  screen.setContentMarginFromScreen(fui::Insets{
      static_cast<int16_t>(safe.y + metrics.topPadding + metrics.headerHeight),
      static_cast<int16_t>(renderer.getScreenWidth() - (safe.x + safe.width)),
      static_cast<int16_t>(renderer.getScreenHeight() - (safe.y + safe.height)), static_cast<int16_t>(safe.x)});
  screen.spacer(static_cast<int16_t>(metrics.verticalSpacing));
  if (books.empty()) {
    screen.centeredText(tr(STR_NO_CLIPPINGS), screen.theme().bodyText);
    return;
  }
  fui::ListProps props;
  props.count = static_cast<uint16_t>(rowItems.size());
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch;
  syncListViewport(screen, props);
  props.items = rowItems.data();
  props.itemsWindowFirst = 0;
  props.itemsWindowCount = static_cast<uint16_t>(rowItems.size());
  screen.list(props);
}
