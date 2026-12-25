#pragma once

#include <Epub/converters/ImageToFramebufferDecoder.h>
#include <HalDisplay.h>

#include <cstdint>
#include <functional>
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
  // True if it drew only a quick version, without gray levels.
  bool renderImage();
  // Draws in gray levels. False if the screen does not support the mode.
  bool drawGrayscale(const std::function<void()>& drawScene);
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
  bool moved = false;
  int lastTouchX = 0;
  int lastTouchY = 0;

  bool dirty = true;
  bool useFastRefresh = true;
  bool firstDraw = true;
  // Set by the first draw: every draw is a finished one, so there are no quick versions.
  bool onePass = false;
  bool needsSettleRefresh = false;
  unsigned long lastInteractionMs = 0;

  static constexpr int kBackSize = 48;
  static constexpr int kZoomBtnW = 72;
  static constexpr int kZoomBtnH = 56;
};
