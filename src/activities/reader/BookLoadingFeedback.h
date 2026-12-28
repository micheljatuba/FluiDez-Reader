#pragma once

#include <cstdint>

class GfxRenderer;

// Passed by value through the loader/reader handoff. Check only between loading
// stages, while the framebuffer is available and before painting page contents.
class BookLoadingFeedback {
  bool pending = false;
  bool indexingJustShown = false;
  uint32_t startedAt = 0;

 public:
  void start();
  void finish() {
    pending = false;
    indexingJustShown = false;
  }
  // Shows "Loading" once, and only when the book is slow to open.
  bool showIfPending(GfxRenderer& renderer);
  // The loader and then the reader ask for this notice while one book opens, and so do a layout
  // change and the build it starts. The second request keeps the notice that is already on screen
  // instead of refreshing the panel with the same pixels.
  void showIndexing(GfxRenderer& renderer);
};
