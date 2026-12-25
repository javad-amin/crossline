#include "WordListActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>
#include <string>
#include <utility>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "activities/reader/DictionaryDefinitionActivity.h"
#include "components/UITheme.h"

namespace fui = freeink::ui;

namespace {
constexpr int DELETE_HOLD_MS = 700;
}

WordListActivity::WordListActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("WordList", renderer, mappedInput, /*wantsTouchLongPress=*/true) {}

void WordListActivity::onEnter() {
  UiListActivity::onEnter();
  reload();
}

const char* WordListActivity::headerTitle() const { return tr(STR_MY_WORDS); }

void WordListActivity::reload() {
  std::vector<SavedWord> loaded;
  if (!wordList::load(loaded)) LOG_ERR("WORDS", "Failed to read the saved words");
  {
    RenderLock lock(*this);
    words = std::move(loaded);
    rowItems.clear();
    rowItems.reserve(words.size() + FIRST_WORD_ROW);
    fui::ListItem saveItem;
    saveItem.label = tr(STR_SAVE_VOCABULARY_LOOKUPS);
    saveItem.subtitle = tr(STR_MY_WORDS_HINT);
    saveItem.toggle = true;
    saveItem.toggleChecked = SETTINGS.vocabularyHistoryEnabled != 0;
    saveItem.actionValue = SAVE_ROW;
    rowItems.push_back(saveItem);
    for (size_t i = 0; i < words.size(); ++i) {
      fui::ListItem item;
      item.label = words[i].word.c_str();
      item.subtitle = words[i].bookTitle.empty() ? nullptr : words[i].bookTitle.c_str();
      item.actionValue = static_cast<int16_t>(i + FIRST_WORD_ROW);
      rowItems.push_back(item);
    }
    nav.selected = std::min<int>(nav.selected, listCount() - 1);
    nav.follow(listCount());
  }
  requestUpdate();
}

void WordListActivity::activateIndex(const int index) {
  if (popup.isActive() || index < 0 || index >= listCount()) return;
  app.clearTapFlash();
  nav.selected = index;
  if (index == SAVE_ROW) {
    SETTINGS.vocabularyHistoryEnabled = SETTINGS.vocabularyHistoryEnabled ? 0 : 1;
    SETTINGS.saveToFile();
    {
      RenderLock lock(*this);
      rowItems[SAVE_ROW].toggleChecked = SETTINGS.vocabularyHistoryEnabled != 0;
    }
    requestUpdate();
    return;
  }
  openWord(words[index - FIRST_WORD_ROW]);
}

void WordListActivity::openWord(const SavedWord& word) {
  std::string definition;
  if (!wordList::readDefinition(word, definition)) {
    showMessage(tr(STR_DICT_READ_FAILED));
    return;
  }
  auto detail =
      makeUniqueNoThrow<DictionaryDefinitionActivity>(renderer, mappedInput, word.word, std::move(definition));
  if (!detail) {
    LOG_ERR("WORDS", "OOM: definition activity");
    return;
  }
  startActivityForResult(std::move(detail), [this](const ActivityResult&) { requestUpdate(); });
}

void WordListActivity::onRowLongPress(const int index) {
  app.clearTapFlash();
  confirmDelete(index);
}

void WordListActivity::confirmDelete(const int index) {
  if (popup.isActive() || index < FIRST_WORD_ROW || index >= listCount()) return;
  nav.selected = index;
  const std::string word = words[index - FIRST_WORD_ROW].word;
  const char* options[] = {tr(STR_CANCEL), tr(STR_DELETE)};
  popup.show(tr(STR_DELETE_WORD_CONFIRM), word.c_str(), options, 2, 0, [this, word](const int choice) {
    if (choice == 1) {
      if (wordList::remove(word)) {
        reload();
      } else {
        showMessage(tr(STR_DELETE_WORD_FAILED));
      }
    }
    requestUpdate();
  });
  requestUpdate();
}

void WordListActivity::showMessage(const char* message) {
  const char* options[] = {tr(STR_OK_BUTTON)};
  popup.showMessage(tr(STR_MY_WORDS), message, options, 1, 0, [this](int) { requestUpdate(); });
  requestUpdate();
}

bool WordListActivity::handleCustomInput() {
  return popup.handleInput(mappedInput, [this] { requestUpdate(); });
}

bool WordListActivity::handleButtons() {
  if (mappedInput.wasLongPressed(MappedInputManager::Button::Confirm, DELETE_HOLD_MS)) {
    confirmDelete(nav.selected);
    return true;
  }
  return UiListActivity::handleButtons();
}

void WordListActivity::buildScreen(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  screen.setContentMarginFromScreen(fui::Insets{
      static_cast<int16_t>(safe.y + metrics.topPadding + metrics.headerHeight),
      static_cast<int16_t>(renderer.getScreenWidth() - (safe.x + safe.width)),
      static_cast<int16_t>(renderer.getScreenHeight() - (safe.y + safe.height)), static_cast<int16_t>(safe.x)});
  screen.spacer(static_cast<int16_t>(metrics.verticalSpacing));

  fui::ListProps props;
  props.items = rowItems.data();
  props.count = static_cast<uint16_t>(rowItems.size());
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch | fui::InputLongPress;
  syncListViewport(screen, props);
#if FREEINK_CAP_TOUCH
  configureSwipeDelete(screen, props);
#endif
  screen.list(props);
}

void WordListActivity::render(RenderLock&& lock) {
  if (popup.processRender(renderer, mappedInput)) return;
  UiListActivity::render(std::move(lock));
}
