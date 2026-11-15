#pragma once

#include <Epub/converters/ImageToFramebufferDecoder.h>
#include <HalDisplay.h>

#include <cstdint>
#include <string>

#include "activities/Activity.h"

class EpubImageViewerActivity final : public Activity {
 public:
  EpubImageViewerActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string imagePath);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&& lock) override;
  bool skipLoopDelay() override { return true; }

 private:
  enum class ImageKind { Unknown, Bmp, Jpeg, Png, Other };

  bool ensureLoaded();
  bool renderImage(bool fastRefresh);
  void adjustZoom(int steps);
  void clampPan();
  bool handleTouch();

  std::string imagePath;
  ImageKind kind = ImageKind::Unknown;
  ImageDimensions dims{0, 0};
  bool loaded = false;
  bool loadFailed = false;

  float fitScale = 1.0f;
  float zoom = 1.0f;
  int panX = 0;
  int panY = 0;

  bool dragging = false;
  int lastTouchX = 0;
  int lastTouchY = 0;

  bool dirty = true;
  bool useFastRefresh = true;
  bool needsSettleRefresh = false;
  unsigned long lastInteractionMs = 0;

  static constexpr int kBackSize = 48;
  static constexpr int kZoomBtnW = 72;
  static constexpr int kZoomBtnH = 56;
};
