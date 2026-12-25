#include "EpubImageViewerActivity.h"

#include <Bitmap.h>
#include <Epub/converters/ImageDecoderFactory.h>
#include <Epub/converters/JpegToFramebufferConverter.h>
#include <Epub/converters/PngToFramebufferConverter.h>
#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalDisplay.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <Utf8.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "ReaderUtils.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {

constexpr unsigned long kSettleMs = 400;

// The mode of book pages: text and gray levels in one refresh, without a flash before or after it.
bool supportsOnePass(const GfxRenderer& renderer) {
  const auto overlay = renderer.grayscaleCapabilities(HalDisplay::GrayscaleMode::Overlay);
  return !display.isInverted() && overlay.supported() && overlay.base == HalDisplay::GrayscaleBase::Combined;
}

bool pointInRect(int x, int y, int rx, int ry, int rw, int rh) {
  return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

}  // namespace

EpubImageViewerActivity::EpubImageViewerActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                                 std::string imagePath)
    : Activity("EpubImageViewer", renderer, mappedInput), imagePath(std::move(imagePath)) {}

void EpubImageViewerActivity::onEnter() {
  Activity::onEnter();
  // Keep current orientation; fit logic uses live screen dimensions.
  loaded = ensureLoaded();
  loadFailed = !loaded;
  dirty = true;
  // The finished picture straight away; only zooming and moving draw a quick version first.
  useFastRefresh = false;
  firstDraw = true;
  requestUpdate();
}

void EpubImageViewerActivity::onExit() { Activity::onExit(); }

bool EpubImageViewerActivity::ensureLoaded() {
  if (imagePath.empty() || !Storage.exists(imagePath.c_str())) {
    LOG_ERR("EIV", "Image missing: %s", imagePath.c_str());
    return false;
  }

  if (FsHelpers::hasBmpExtension(imagePath)) {
    kind = ImageKind::Bmp;
  } else if (FsHelpers::hasJpgExtension(imagePath)) {
    kind = ImageKind::Jpeg;
  } else if (FsHelpers::hasPngExtension(imagePath)) {
    kind = ImageKind::Png;
  } else {
    kind = ImageKind::Other;
  }

  bool ok = false;
  if (kind == ImageKind::Bmp) {
    HalFile file;
    if (Storage.openFileForRead("EIV", imagePath, file)) {
      Bitmap bmp(file, true);
      if (bmp.parseHeaders() == BmpReaderError::Ok) {
        dims.width = static_cast<int16_t>(bmp.getWidth());
        dims.height = static_cast<int16_t>(bmp.getHeight());
        ok = dims.width > 0 && dims.height > 0;
      }
      file.close();
    }
  } else if (kind == ImageKind::Jpeg) {
    ok = JpegToFramebufferConverter::getDimensionsStatic(imagePath, dims);
  } else if (kind == ImageKind::Png) {
    ok = PngToFramebufferConverter::getDimensionsStatic(imagePath, dims);
  } else {
    const auto* dec = ImageDecoderFactory::getDecoder(imagePath);
    if (dec) ok = dec->getDimensions(imagePath, dims);
  }

  if (!ok || dims.width <= 0 || dims.height <= 0) {
    LOG_ERR("EIV", "Failed to read dimensions: %s", imagePath.c_str());
    return false;
  }

  const int sw = renderer.getScreenWidth();
  const int sh = renderer.getScreenHeight();
  const int viewH = std::max(1, sh - kZoomBtnH);
  fitScale = std::min(static_cast<float>(sw) / static_cast<float>(dims.width),
                      static_cast<float>(viewH) / static_cast<float>(dims.height));
  if (fitScale <= 0.0f) fitScale = 1.0f;
  // Fit to view without upscaling tiny images past 1:1 unnecessarily, but allow fit-down.
  if (fitScale > 1.0f) fitScale = 1.0f;
  zoom = 1.0f;
  panX = 0;
  panY = 0;
  clampPan();
  return true;
}

void EpubImageViewerActivity::clampPan() {
  const int sw = renderer.getScreenWidth();
  const int sh = renderer.getScreenHeight();
  const int viewH = std::max(1, sh - kZoomBtnH);
  const float scale = fitScale * zoom;
  const int dw = std::max(1, static_cast<int>(std::lround(dims.width * scale)));
  const int dh = std::max(1, static_cast<int>(std::lround(dims.height * scale)));
  if (dw <= sw) {
    panX = 0;
  } else {
    const int maxPan = (dw - sw) / 2 + 1;
    panX = std::max(-maxPan, std::min(maxPan, panX));
  }
  if (dh <= viewH) {
    panY = 0;
  } else {
    const int maxPan = (dh - viewH) / 2 + 1;
    panY = std::max(-maxPan, std::min(maxPan, panY));
  }
}

bool EpubImageViewerActivity::renderImage() {
  const ReaderUtils::ReaderRefreshScope readerRefresh;
  const int sw = renderer.getScreenWidth();
  const int sh = renderer.getScreenHeight();
  const int viewH = std::max(1, sh - kZoomBtnH);

  // Draws over a cleared screen.
  const auto drawScene = [&]() {
    if (loadFailed || !loaded) {
      renderer.drawCenteredText(UI_10_FONT_ID, viewH / 2, tr(STR_FILE_OPEN_FAILED), true);
    } else {
      const float scale = fitScale * zoom;
      const int dw = std::max(1, static_cast<int>(std::lround(dims.width * scale)));
      const int dh = std::max(1, static_cast<int>(std::lround(dims.height * scale)));
      const int x = (sw - dw) / 2 + panX;
      const int y = (viewH - dh) / 2 + panY;

      bool ok = false;
      if (kind == ImageKind::Bmp) {
        HalFile file;
        if (Storage.openFileForRead("EIV", imagePath, file)) {
          Bitmap bmp(file, true);
          if (bmp.parseHeaders() == BmpReaderError::Ok) {
            ok = renderer.drawBitmap(bmp, x, y, dw, dh);
          }
          file.close();
        }
      } else if (kind == ImageKind::Jpeg) {
        JpegToFramebufferConverter dec;
        RenderConfig cfg{x, y, dw, dh};
        cfg.useExactDimensions = true;
        cfg.useGrayscale = true;
        cfg.useDithering = true;
        ok = dec.decodeToFramebuffer(imagePath, renderer, cfg);
      } else if (kind == ImageKind::Png) {
        PngToFramebufferConverter dec;
        RenderConfig cfg{x, y, dw, dh};
        cfg.useExactDimensions = true;
        cfg.useGrayscale = true;
        cfg.useDithering = true;
        ok = dec.decodeToFramebuffer(imagePath, renderer, cfg);
      } else {
        auto* dec = ImageDecoderFactory::getDecoder(imagePath);
        if (dec) {
          RenderConfig cfg{x, y, dw, dh};
          cfg.useExactDimensions = true;
          cfg.useGrayscale = true;
          cfg.useDithering = true;
          ok = dec->decodeToFramebuffer(imagePath, renderer, cfg);
        }
      }

      if (!ok) {
        LOG_ERR("EIV", "Render failed: %s", imagePath.c_str());
        renderer.clearScreen(0xFF);
        renderer.drawCenteredText(UI_10_FONT_ID, viewH / 2, tr(STR_FILE_OPEN_FAILED), true);
      }
    }

    // Top-left back button (small, always visible)
    renderer.fillRect(0, 0, kBackSize, kBackSize, false);
    renderer.drawRect(0, 0, kBackSize, kBackSize, true);
    renderer.drawLine(14, 24, 34, 24, true);
    renderer.drawLine(14, 24, 22, 16, true);
    renderer.drawLine(14, 24, 22, 32, true);

    // Bottom zoom controls
    const int by = sh - kZoomBtnH;
    renderer.fillRect(0, by, kZoomBtnW, kZoomBtnH, false);
    renderer.drawRect(0, by, kZoomBtnW, kZoomBtnH, true);
    {
      const int cx = kZoomBtnW / 2;
      const int cy = by + kZoomBtnH / 2;
      renderer.fillRect(cx - 12, cy - 2, 24, 4, true);
    }

    renderer.fillRect(sw - kZoomBtnW, by, kZoomBtnW, kZoomBtnH, false);
    renderer.drawRect(sw - kZoomBtnW, by, kZoomBtnW, kZoomBtnH, true);
    {
      const int cx = sw - kZoomBtnW / 2;
      const int cy = by + kZoomBtnH / 2;
      renderer.fillRect(cx - 12, cy - 2, 24, 4, true);
      renderer.fillRect(cx - 2, cy - 12, 4, 24, true);
    }

    char hint[32];
    snprintf(hint, sizeof(hint), "%d%%", static_cast<int>(std::lround(zoom * 100.0f)));
    const int midX = kZoomBtnW;
    const int midW = sw - (2 * kZoomBtnW);
    if (midW > 0) {
      renderer.fillRect(midX, by, midW, kZoomBtnH, false);
      renderer.drawRect(midX, by, midW, kZoomBtnH, true);
      const int textW = renderer.getTextWidth(SMALL_FONT_ID, hint);
      const int textX = midX + std::max(0, (midW - textW) / 2);
      const int textY = by + std::max(0, (kZoomBtnH - renderer.getLineHeight(SMALL_FONT_ID)) / 2);
      renderer.drawText(SMALL_FONT_ID, textX, textY, hint, true);
    }
  };

  onePass = supportsOnePass(renderer);
  if (useFastRefresh && !onePass) {
    renderer.clearScreen();
    drawScene();
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
    return true;
  }

  if (loaded && drawGrayscale(drawScene)) return false;

  // Fallback: single-pass dithered render.
  renderer.clearScreen();
  drawScene();
  renderer.displayBuffer(HalDisplay::HALF_REFRESH);
  return false;
}

bool EpubImageViewerActivity::drawGrayscale(const std::function<void()>& drawScene) {
  using Mode = HalDisplay::GrayscaleMode;
  const auto supports = [this](const Mode mode) { return renderer.grayscaleCapabilities(mode).supported(); };

  // Without the one-pass mode, Direct also draws all gray levels in one refresh, but the refresh after it is a
  // full one. So it is for the first draw only. The other modes add the gray levels to a black and white picture
  // that is drawn first, and night mode needs that picture.
  bool fullPlanes = false;
  if (onePass) {
    display.setOverlayFullTone(true);
    renderer.clearScreen();
    drawScene();
    renderer.displayGrayscaleBase(Mode::Overlay, HalDisplay::FAST_REFRESH);
  } else if (firstDraw && !display.isInverted() && supports(Mode::Direct)) {
    fullPlanes = renderer.displayGrayscaleBase(Mode::Direct);
  }
  if (!onePass && !fullPlanes) {
    if (!supports(Mode::Absolute) && !supports(Mode::Overlay)) return false;
    renderer.clearScreen();
    drawScene();
    fullPlanes = supports(Mode::Absolute) && renderer.displayGrayscaleBase(Mode::Absolute);
    if (!fullPlanes) renderer.displayGrayscaleBase(HalDisplay::HALF_REFRESH);
  }

  for (const auto plane : {GfxRenderer::GRAYSCALE_LSB, GfxRenderer::GRAYSCALE_MSB}) {
    renderer.clearScreen(fullPlanes ? 0xFF : 0x00);
    renderer.setRenderMode(plane);
    drawScene();
    if (plane == GfxRenderer::GRAYSCALE_LSB) {
      renderer.copyGrayscaleLsbBuffers();
    } else {
      renderer.copyGrayscaleMsbBuffers();
    }
  }
  renderer.displayGrayBuffer();
  display.setOverlayFullTone(false);

  renderer.setRenderMode(GfxRenderer::BW);
  renderer.clearScreen();
  drawScene();
  renderer.cleanupGrayscaleWithFrameBuffer();
  return true;
}

void EpubImageViewerActivity::adjustZoom(int steps) {
  static constexpr float kLevels[] = {1.0f, 1.5f, 2.0f, 3.0f, 4.0f};
  int idx = 0;
  float best = 1e9f;
  for (int i = 0; i < static_cast<int>(sizeof(kLevels) / sizeof(kLevels[0])); ++i) {
    float d = std::fabs(zoom - kLevels[i]);
    if (d < best) {
      best = d;
      idx = i;
    }
  }
  idx = std::max(0, std::min(static_cast<int>(sizeof(kLevels) / sizeof(kLevels[0])) - 1, idx + steps));
  zoom = kLevels[idx];
  clampPan();
  dirty = true;
  useFastRefresh = true;
  needsSettleRefresh = true;
  lastInteractionMs = millis();
}

bool EpubImageViewerActivity::handleTouch() {
  if (!mappedInput.hasTouch()) return false;

  const int sw = renderer.getScreenWidth();
  const int sh = renderer.getScreenHeight();
  const int by = sh - kZoomBtnH;

  int tx = 0, ty = 0;
  if (mappedInput.wasScreenTapped(tx, ty)) {
    if (pointInRect(tx, ty, 0, 0, kBackSize, kBackSize)) {
      finish();
      return true;
    }
    if (pointInRect(tx, ty, 0, by, kZoomBtnW, kZoomBtnH)) {
      adjustZoom(-1);
      requestUpdate();
      return true;
    }
    if (pointInRect(tx, ty, sw - kZoomBtnW, by, kZoomBtnW, kZoomBtnH)) {
      adjustZoom(+1);
      requestUpdate();
      return true;
    }
    // Tap anywhere between - and + to reset to 100%
    if (pointInRect(tx, ty, kZoomBtnW, by, sw - 2 * kZoomBtnW, kZoomBtnH)) {
      zoom = 1.0f;
      panX = 0;
      panY = 0;
      clampPan();
      dirty = true;
      useFastRefresh = true;
      needsSettleRefresh = true;
      lastInteractionMs = millis();
      requestUpdate();
      return true;
    }
    // Tap image area: zoom in when at fit; when zoomed, pan in four directions.
    // Left/right take priority (full height); top/bottom only in center horizontal band.
    if (zoom <= 1.01f) {
      adjustZoom(+1);
    } else {
      const int viewH = std::max(1, sh - kZoomBtnH);
      const int stepX = std::max(48, (sw * 35) / 100);
      const int stepY = std::max(48, (viewH * 35) / 100);
      int dPanX = 0;
      int dPanY = 0;
      if (tx < sw / 3) {
        dPanX = stepX;  // tap left -> show more left
      } else if (tx >= (2 * sw) / 3) {
        dPanX = -stepX;  // tap right -> show more right
      } else if (ty < viewH / 3) {
        dPanY = stepY;  // tap top (center band) -> show more top
      } else if (ty >= (2 * viewH) / 3) {
        dPanY = -stepY;  // tap bottom (center band) -> show more bottom
      }
      if (dPanX != 0 || dPanY != 0) {
        panX += dPanX;
        panY += dPanY;
        clampPan();
      }
      dirty = true;
      useFastRefresh = true;
      needsSettleRefresh = true;
      lastInteractionMs = millis();
    }
    requestUpdate();
    return true;
  }

  // Drag to pan when zoomed (excluding controls and bottom bar)
  int px = 0, py = 0;
  if (mappedInput.wasScreenTouchDown(px, py)) {
    if (!pointInRect(px, py, 0, 0, kBackSize, kBackSize) && !pointInRect(px, py, 0, by, sw, kZoomBtnH)) {
      dragging = (zoom > 1.01f);
      lastTouchX = px;
      lastTouchY = py;
    }
  }
  if (mappedInput.isScreenTouchHeld(px, py)) {
    if (dragging && zoom > 1.01f) {
      const int dx = px - lastTouchX;
      const int dy = py - lastTouchY;
      if (dx != 0 || dy != 0) {
        panX += dx;
        panY += dy;
        clampPan();
        lastTouchX = px;
        lastTouchY = py;
        // A finished draw is too slow to follow the finger, so the picture moves on release.
        if (onePass) {
          moved = true;
          return true;
        }
        dirty = true;
        useFastRefresh = true;
        needsSettleRefresh = true;
        lastInteractionMs = millis();
        requestUpdate();
        return true;
      }
    }
    lastTouchX = px;
    lastTouchY = py;
  }
  if (mappedInput.wasScreenTouchReleased()) {
    if (dragging) {
      dragging = false;
      if (onePass) {
        if (!moved) return true;
        moved = false;
        dirty = true;
        requestUpdate();
        return true;
      }
      needsSettleRefresh = true;
      lastInteractionMs = millis();
      requestUpdate();
      return true;
    }
  }

  return false;
}

void EpubImageViewerActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    finish();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    if (zoom > 1.01f) {
      zoom = 1.0f;
      panX = 0;
      panY = 0;
      clampPan();
      dirty = true;
      useFastRefresh = true;
      needsSettleRefresh = true;
      lastInteractionMs = millis();
      requestUpdate();
    } else {
      finish();
    }
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Up) ||
      mappedInput.wasReleased(MappedInputManager::Button::Right) ||
      mappedInput.wasReleased(MappedInputManager::Button::PageForward)) {
    adjustZoom(+1);
    requestUpdate();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Down) ||
      mappedInput.wasReleased(MappedInputManager::Button::Left) ||
      mappedInput.wasReleased(MappedInputManager::Button::PageBack)) {
    adjustZoom(-1);
    requestUpdate();
    return;
  }

  if (handleTouch()) return;

  // After interaction settles, do one cleaner refresh to reduce e-ink ghosting
  if (needsSettleRefresh && !dragging && !dirty && (millis() - lastInteractionMs >= kSettleMs)) {
    needsSettleRefresh = false;
    dirty = true;
    useFastRefresh = false;  // quality settle
    requestUpdate();
  }
}

void EpubImageViewerActivity::render(RenderLock&&) {
  if (!dirty) return;
  // Cleared first: a touch during the draw asks for another one.
  dirty = false;
  const bool quickVersion = renderImage();
  firstDraw = false;
  // If we just did a fast interaction refresh, keep settle pending; if we did settle, it's clean.
  if (!quickVersion) {
    needsSettleRefresh = false;
  }
}
