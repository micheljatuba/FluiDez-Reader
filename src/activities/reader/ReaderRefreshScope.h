#pragma once

#include <GfxRenderer.h>

namespace ReaderUtils {

// Marks a refresh as part of the reading page. X4 Pro panels then draw text in
// one pass with their page-turn waveforms, and keep the page's anti-aliased
// state for the next turn. The first refresh outside this scope tells the
// driver that the book was left, and it cleans the page's shadow once.
//
// Use it for the page and for anything drawn over it. Hold it under RenderLock
// until the anti-aliasing pass and its cleanup are done.
class ReaderRefreshScope {
 public:
  // pageHasImages: pictures need the four-tone waveform instead of the text one.
  explicit ReaderRefreshScope(const GfxRenderer& renderer, const bool active = true, const bool pageHasImages = false)
      : renderer(renderer), active(active) {
    if (active) renderer.setReaderRefresh(true, pageHasImages);
  }
  ~ReaderRefreshScope() {
    if (active) renderer.setReaderRefresh(false);
  }
  ReaderRefreshScope(const ReaderRefreshScope&) = delete;
  ReaderRefreshScope& operator=(const ReaderRefreshScope&) = delete;

 private:
  const GfxRenderer& renderer;
  const bool active;
};

// For selections, notices and drawers drawn over an open book.
inline void displayOverPage(const GfxRenderer& renderer, const bool overBook = true) {
  const ReaderRefreshScope readerRefresh(renderer, overBook);
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

}  // namespace ReaderUtils
