#include "BookLoadingFeedback.h"

#include <Arduino.h>
#include <GfxRenderer.h>
#include <I18n.h>

#include "ReaderRefreshScope.h"
#include "components/UITheme.h"

void BookLoadingFeedback::start() {
  pending = true;
  startedAt = millis();
}

bool BookLoadingFeedback::showIfPending(GfxRenderer& renderer) {
  if (!renderer.hasFrameBuffer() || !pending) return false;
  // The notice holds the panel for half a second and makes the page after it need a clean refresh.
  // A quick open is over before that pays off.
  constexpr uint32_t LOADING_DELAY_MS = 800;
  if (static_cast<uint32_t>(millis() - startedAt) < LOADING_DELAY_MS) return false;
  finish();
  // A prior notice may have a different size or orientation. Replace its pixels.
  renderer.clearScreen();
  const ReaderUtils::ReaderRefreshScope readerRefresh(renderer);  // May replace a page of an open book.
  GUI.drawPopup(renderer, tr(STR_LOADING));
  return true;
}

void BookLoadingFeedback::showIndexing(GfxRenderer& renderer) {
  const bool alreadyOnScreen = indexingJustShown;
  finish();
  if (alreadyOnScreen || !renderer.hasFrameBuffer()) return;
  renderer.clearScreen();
  const ReaderUtils::ReaderRefreshScope readerRefresh(renderer);
  GUI.drawPopup(renderer, tr(STR_INDEXING));
  indexingJustShown = true;
}
