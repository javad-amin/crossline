#include "EpubReaderClippingDetailActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>

#include "ClippingStore.h"
#include "activities/util/KeyboardEntryActivity.h"
#include "components/UITheme.h"
#include "components/UiAppHelpers.h"
#include "fontIds.h"

namespace {
constexpr int NOTE_MAX_LEN = 512;

std::vector<std::string> wrapText(GfxRenderer& renderer, int fontId, int maxWidth, const std::string& text) {
  std::vector<std::string> out;
  if (maxWidth <= 0) {
    out.push_back(text);
    return out;
  }
  std::string current;
  size_t i = 0;
  while (i <= text.size()) {
    const bool end = i == text.size();
    const char c = end ? '\n' : text[i];
    if (c == '\n' || c == '\r') {
      out.push_back(current);
      current.clear();
      if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
      ++i;
      continue;
    }
    current.push_back(c);
    if (!current.empty() && renderer.getTextWidth(fontId, current.c_str()) > maxWidth && current.size() > 1) {
      const char last = current.back();
      current.pop_back();
      out.push_back(current);
      current.clear();
      current.push_back(last);
    }
    ++i;
  }
  if (!current.empty() || out.empty()) out.push_back(current);
  return out;
}
}  // namespace

EpubReaderClippingDetailActivity::EpubReaderClippingDetailActivity(GfxRenderer& renderer,
                                                                   MappedInputManager& mappedInput,
                                                                   size_t clippingIndex)
    : Activity("ClippingDetail", renderer, mappedInput), clippingIndex(clippingIndex) {}

void EpubReaderClippingDetailActivity::onEnter() {
  Activity::onEnter();
  reload();
  updateRequired = true;
}

void EpubReaderClippingDetailActivity::onExit() { Activity::onExit(); }

void EpubReaderClippingDetailActivity::reload() {
  const Clipping* c = CLIPPINGS.clippingAt(clippingIndex);
  chapterTitle = c && c->chapterTitle[0] ? c->chapterTitle : tr(STR_CLIPPINGS);
  highlightText.clear();
  noteText.clear();
  if (c) {
    CLIPPINGS.readClippingText(clippingIndex, highlightText);
    CLIPPINGS.readClippingNote(clippingIndex, noteText);
  }
  buildLines();
}

void EpubReaderClippingDetailActivity::buildLines() {
  highlightLines.clear();
  noteLines.clear();
  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const int maxWidth = safe.width - metrics.contentSidePadding * 2;
  auto wrapInto = [&](std::vector<std::string>& dest, int fontId, const std::string& text) {
    auto wrapped = wrapText(renderer, fontId, maxWidth, text);
    for (auto& l : wrapped) dest.push_back(std::move(l));
  };
  wrapInto(highlightLines, UI_10_FONT_ID, highlightText.empty() ? std::string(tr(STR_EMPTY)) : highlightText);
  if (noteText.empty()) {
    noteLines.push_back("");
  } else {
    wrapInto(noteLines, NOTES_HAND_12_FONT_ID, noteText);
  }
}

void EpubReaderClippingDetailActivity::openActions() {
  popupActive = true;
  static constexpr StrId OPTIONS[] = {StrId::STR_EDIT_NOTE, StrId::STR_GO_TO_PASSAGE, StrId::STR_DELETE,
                                      StrId::STR_CANCEL};
  actionPopup.show(StrId::STR_CLIPPINGS, OPTIONS, 4, 0, [this](int idx) {
    popupActive = false;
    if (idx == 0)
      editNote();
    else if (idx == 1)
      goToPassage();
    else if (idx == 2)
      deleteClipping();
    else
      updateRequired = true;
  });
  updateRequired = true;
}

void EpubReaderClippingDetailActivity::editNote() {
  const std::string title = tr(STR_EDIT_NOTE);
  auto keyboard = makeUniqueNoThrow<KeyboardEntryActivity>(renderer, mappedInput, title, noteText, NOTE_MAX_LEN);
  if (!keyboard) return;
  startActivityForResult(std::move(keyboard), [this](const ActivityResult& result) {
    if (!result.isCancelled) {
      const auto& k = std::get<KeyboardResult>(result.data);
      if (CLIPPINGS.setClippingNote(clippingIndex, k.text)) {
        noteText = k.text;
        buildLines();
      } else {
        LOG_ERR("CLIP", "Failed to save clipping note");
      }
    }
    updateRequired = true;
  });
}

void EpubReaderClippingDetailActivity::goToPassage() {
  const Clipping* c = CLIPPINGS.clippingAt(clippingIndex);
  if (!c) return;
  ProgressChangeResult result;
  result.spineIndex = c->spineIndex;
  result.page = c->startPage;
  if (c->startOffset != UINT32_MAX) {
    result.hasVisibleTextOffset = true;
    result.visibleTextOffset = c->startOffset;
  }
  setResult(std::move(result));
  finish();
}

void EpubReaderClippingDetailActivity::deleteClipping() {
  if (!CLIPPINGS.removeClippingAt(clippingIndex)) {
    LOG_ERR("CLIP", "Failed to delete clipping %u", static_cast<unsigned>(clippingIndex));
    static constexpr StrId DONE_OPT[] = {StrId::STR_DONE};
    actionPopup.show(StrId::STR_CLIPPING_DELETE_FAILED, DONE_OPT, 1, 0, [this](int) { updateRequired = true; });
    updateRequired = true;
    return;
  }
  finish();
}

void EpubReaderClippingDetailActivity::loop() {
  if (actionPopup.handleInput(mappedInput, [this] { updateRequired = true; })) {
    if (updateRequired) {
      renderScreen();
      updateRequired = false;
    }
    return;
  }
  if (popupActive) {
    popupActive = false;
    updateRequired = true;
  }

  int tx = 0, ty = 0;
  if (mappedInput.wasScreenTapped(tx, ty)) {
    if (gotoBtnW > 0 && tx >= gotoBtnX && tx < gotoBtnX + gotoBtnW && ty >= gotoBtnY && ty < gotoBtnY + gotoBtnH) {
      goToPassage();
      return;
    }
    if (deleteBtnW > 0 && tx >= deleteBtnX && tx < deleteBtnX + deleteBtnW && ty >= deleteBtnY &&
        ty < deleteBtnY + deleteBtnH) {
      deleteClipping();
      return;
    }
    if (noteBoxW > 0 && tx >= noteBoxX && tx < noteBoxX + noteBoxW && ty >= noteBoxY && ty < noteBoxY + noteBoxH) {
      editNote();
      return;
    }
  }

  if (mappedInput.wasLongPressed(MappedInputManager::Button::Confirm, 700)) {
    openActions();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    finish();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    editNote();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Up) ||
      mappedInput.wasReleased(MappedInputManager::Button::Left)) {
    if (scrollOffset > 0) {
      --scrollOffset;
      updateRequired = true;
    }
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Down) ||
      mappedInput.wasReleased(MappedInputManager::Button::Right)) {
    const int maxScroll = std::max(0, static_cast<int>(highlightLines.size()) - highlightLinesPerPage);
    if (scrollOffset < maxScroll) {
      ++scrollOffset;
      updateRequired = true;
    }
  }

  if (updateRequired) {
    renderScreen();
    updateRequired = false;
  }
}

void EpubReaderClippingDetailActivity::renderScreen() {
  renderer.clearScreen();
  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);

  const int screenX = safe.x;
  const int screenW = safe.width;
  const int contentX = screenX + metrics.contentSidePadding;
  const int contentW = screenW - metrics.contentSidePadding * 2;

  const int hintsY = safe.y + safe.height - metrics.buttonHintsHeight;
  const int actionBtnH = std::max(44, renderer.getLineHeight(UI_10_FONT_ID) + 18);
  const int actionBtnY = hintsY - actionBtnH - 6;
  const int top = safe.y + metrics.topPadding + metrics.verticalSpacing;
  const int available = actionBtnY - top - 8;

  // Layout: highlight sized to content, note gets the remaining space.
  const int highlightLineH = renderer.getLineHeight(UI_10_FONT_ID) + 2;
  const int noteLineH = std::max(28, renderer.getLineHeight(NOTES_HAND_12_FONT_ID) + 10);
  const int maxHighlightH = available / 2;
  const int wantedHighlightH = static_cast<int>(highlightLines.size()) * highlightLineH;
  int highlightAreaH = std::clamp(wantedHighlightH, highlightLineH * 2, std::max(highlightLineH * 2, maxHighlightH));
  int noteAreaH = available - highlightAreaH - 8;
  const int minNoteH = noteLineH * 3 + 8;
  if (noteAreaH < minNoteH) {
    noteAreaH = std::max(minNoteH, available - highlightLineH * 2 - 8);
    highlightAreaH = std::max(highlightLineH * 2, available - noteAreaH - 8);
  }

  highlightLinesPerPage = std::max(1, highlightAreaH / highlightLineH);
  const int maxScroll = std::max(0, static_cast<int>(highlightLines.size()) - highlightLinesPerPage);
  if (scrollOffset > maxScroll) scrollOffset = maxScroll;

  // Highlight text
  for (int i = 0; i < highlightLinesPerPage && scrollOffset + i < static_cast<int>(highlightLines.size()); ++i) {
    renderer.drawText(UI_10_FONT_ID, contentX, top + i * highlightLineH, highlightLines[scrollOffset + i].c_str());
  }

  // Notebook-style note box
  noteBoxX = screenX + 8;
  noteBoxW = screenW - 16;
  noteBoxY = top + highlightAreaH + 8;
  noteBoxH = noteAreaH;
  if (noteBoxY + noteBoxH > actionBtnY - 4) noteBoxH = actionBtnY - 4 - noteBoxY;

  const int marginLineX = noteBoxX + 28;
  const int noteTextX = marginLineX + 10;
  const int noteTextMaxW = noteBoxX + noteBoxW - noteTextX - 8;

  // Ruled lines
  for (int yLine = noteBoxY + noteLineH; yLine < noteBoxY + noteBoxH; yLine += noteLineH) {
    renderer.drawLine(noteBoxX, yLine, noteBoxX + noteBoxW, yLine, true);
  }
  // Margin line
  renderer.drawLine(marginLineX, noteBoxY, marginLineX, noteBoxY + noteBoxH, true);
  renderer.drawLine(marginLineX + 2, noteBoxY, marginLineX + 2, noteBoxY + noteBoxH, true);

  // Note text
  int noteY = noteBoxY + 4;
  if (noteText.empty()) {
    renderer.drawText(NOTES_HAND_12_FONT_ID, noteTextX, noteY, tr(STR_NO_NOTE), true);
  } else {
    for (const auto& nl : noteLines) {
      if (noteY + noteLineH > noteBoxY + noteBoxH) break;
      std::string s = nl;
      while (!s.empty() && renderer.getTextWidth(NOTES_HAND_12_FONT_ID, s.c_str()) > noteTextMaxW) {
        if (s.size() > 3)
          s.resize(s.size() - 4);
        else {
          s.clear();
          break;
        }
        s += "...";
      }
      if (!s.empty()) renderer.drawText(NOTES_HAND_12_FONT_ID, noteTextX, noteY, s.c_str(), true);
      noteY += noteLineH;
    }
  }

  // Bottom action buttons filling width
  const int gap = 10;
  const int btnW = (contentW - gap) / 2;
  gotoBtnX = contentX;
  gotoBtnY = actionBtnY;
  gotoBtnW = btnW;
  gotoBtnH = actionBtnH;
  deleteBtnX = contentX + btnW + gap;
  deleteBtnY = actionBtnY;
  deleteBtnW = contentW - btnW - gap;
  deleteBtnH = actionBtnH;

  renderer.fillRect(gotoBtnX, gotoBtnY, gotoBtnW, gotoBtnH);
  renderer.drawRect(gotoBtnX, gotoBtnY, gotoBtnW, gotoBtnH);
  const char* goLabel = tr(STR_GO_TO_PASSAGE);
  const int goTw = renderer.getTextWidth(UI_10_FONT_ID, goLabel);
  renderer.drawText(UI_10_FONT_ID, gotoBtnX + (gotoBtnW - goTw) / 2,
                    gotoBtnY + (gotoBtnH - renderer.getLineHeight(UI_10_FONT_ID)) / 2, goLabel, false);

  renderer.drawRect(deleteBtnX, deleteBtnY, deleteBtnW, deleteBtnH);
  const char* delLabel = tr(STR_DELETE);
  const int delTw = renderer.getTextWidth(UI_10_FONT_ID, delLabel);
  renderer.drawText(UI_10_FONT_ID, deleteBtnX + (deleteBtnW - delTw) / 2,
                    deleteBtnY + (deleteBtnH - renderer.getLineHeight(UI_10_FONT_ID)) / 2, delLabel, true);

  const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_EDIT_NOTE), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);

  // Render the options popup last; processRender arms uiReady so touch/button
  // selection dispatches, and it flushes the buffer itself. Without this the
  // popup is invisible and its callbacks never fire.
  if (actionPopup.isActive()) {
    actionPopup.processRender(renderer, mappedInput);
    return;
  }
  renderer.displayBuffer();
}
