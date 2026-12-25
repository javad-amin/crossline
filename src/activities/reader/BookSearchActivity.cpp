#include "BookSearchActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <LibraryText.h>
#include <Logging.h>

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <utility>

#include "activities/ActivityResult.h"
#include "components/UITheme.h"
#include "search/ChapterSearch.h"

namespace fui = freeink::ui;

namespace {
constexpr size_t READ_CHUNK_BYTES = 4096;
// Each update is a screen refresh.
constexpr unsigned long PUBLISH_INTERVAL_MS = 3000;

std::string format(const char* text, const int value) {
  char buffer[64];
  snprintf(buffer, sizeof(buffer), text, value);
  return buffer;
}
}  // namespace

BookSearchActivity::BookSearchActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                       std::shared_ptr<Epub> epub, const std::string& phrase)
    : UiListActivity("BookSearch", renderer, mappedInput), epub(std::move(epub)), foldedPhrase(library::fold(phrase)) {}

void BookSearchActivity::onEnter() {
  UiListActivity::onEnter();
  done = foldedPhrase.empty();
  publish();
}

void BookSearchActivity::loop() {
  UiListActivity::loop();
  if (done) return;
  searchNextChapter();
  if (done || millis() - lastPublishMs >= PUBLISH_INTERVAL_MS) publish();
}

void BookSearchActivity::searchNextChapter() {
  const int spineIndex = nextSpineIndex++;
  if (spineIndex >= epub->getSpineItemsCount()) {
    done = true;
    return;
  }
  const size_t firstNew = found.size();
  ChapterSearch search(foldedPhrase, [this, spineIndex](ChapterSearch::Match&& match) {
    if (results.size() + found.size() < MAX_RESULTS) {
      found.push_back({std::move(match.excerpt), {}, spineIndex, match.textOffset});
    }
  });
  const std::string href = epub->getSpineItem(spineIndex).href;
  if (!epub->readItemContentsToStream(href, search, READ_CHUNK_BYTES) || !search.finish()) {
    LOG_ERR("FIND", "Could not search all of %s", href.c_str());
  }

  if (found.size() > firstNew) {
    const size_t bookSize = std::max<size_t>(1, epub->getBookSize());
    const size_t before = spineIndex > 0 ? epub->getCumulativeSpineItemSize(spineIndex - 1) : 0;
    std::string place = std::to_string(static_cast<uint64_t>(before) * 100 / bookSize) + "%";
    const int tocIndex = epub->getTocIndexForSpineIndex(spineIndex);
    if (tocIndex >= 0) place += " - " + epub->getTocItem(tocIndex).title;
    for (size_t i = firstNew; i < found.size(); ++i) found[i].place = place;
  }
  done = results.size() + found.size() >= MAX_RESULTS;
}

void BookSearchActivity::publish() {
  {
    RenderLock lock(*this);
    results.insert(results.end(), std::make_move_iterator(found.begin()), std::make_move_iterator(found.end()));
    found.clear();
    // The strings moved, so every row needs its new pointers.
    rowItems.clear();
    rowItems.reserve(results.size());
    for (const Result& result : results) {
      fui::ListItem item;
      item.label = result.excerpt.c_str();
      item.subtitle = result.place.c_str();
      item.actionValue = static_cast<int16_t>(rowItems.size());
      rowItems.push_back(item);
    }
    if (done) {
      title = format(tr(STR_BOOK_SEARCH_RESULTS), static_cast<int>(results.size()));
    } else {
      const int chapters = std::max(1, epub->getSpineItemsCount());
      title = format(tr(STR_BOOK_SEARCH_PROGRESS), nextSpineIndex * 100 / chapters);
    }
    showEmpty = done && results.empty();
  }
  lastPublishMs = millis();
  requestUpdate();
}

void BookSearchActivity::activateIndex(const int index) {
  if (index < 0 || index >= listCount()) return;
  app.clearTapFlash();
  done = true;
  const Result& result = results[static_cast<size_t>(index)];
  ProgressChangeResult target{};
  target.spineIndex = result.spineIndex;
  target.hasVisibleTextOffset = true;
  target.visibleTextOffset = result.textOffset;
  setResult(std::move(target));
  finish();
}

void BookSearchActivity::onBackButton() {
  done = true;
  ActivityResult result;
  result.isCancelled = true;
  setResult(std::move(result));
  finish();
}

void BookSearchActivity::buildScreen(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  screen.setContentMarginFromScreen(fui::Insets{
      static_cast<int16_t>(safe.y + metrics.topPadding + metrics.headerHeight),
      static_cast<int16_t>(renderer.getScreenWidth() - (safe.x + safe.width)),
      static_cast<int16_t>(renderer.getScreenHeight() - (safe.y + safe.height)), static_cast<int16_t>(safe.x)});
  screen.spacer(static_cast<int16_t>(metrics.verticalSpacing));
  if (rowItems.empty()) {
    if (showEmpty) screen.centeredText(tr(STR_BOOK_SEARCH_EMPTY), screen.theme().bodyText);
    return;
  }

  fui::ListProps props;
  props.items = rowItems.data();
  props.count = static_cast<uint16_t>(rowItems.size());
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch;
  props.labelText = screen.theme().bodyText;
  props.labelText.maxLines = 3;
  syncListViewport(screen, props);
  screen.list(props);
}
