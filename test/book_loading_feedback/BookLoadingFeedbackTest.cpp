#include <Arduino.h>

#include <cassert>

#include "BookLoadingFeedback.h"
#include "components/UITheme.h"

TestTheme GUI;

int main() {
  GfxRenderer renderer;
  BookLoadingFeedback feedback;
  assert(!feedback.showIfPending(renderer));  // Direct reader construction is quiet.

  // A quick open goes straight to the page.
  testMillis = UINT32_MAX - 100;  // The clock may wrap while a book opens.
  feedback.start();
  assert(!feedback.showIfPending(renderer));
  testMillis += 799;
  assert(!feedback.showIfPending(renderer));
  feedback.finish();
  testMillis += 5000;
  assert(!feedback.showIfPending(renderer));
  assert(GUI.draws == 0);

  const auto startSlowOpen = [&] {
    feedback.start();
    testMillis += 800;
  };

  startSlowOpen();
  renderer.available = false;
  assert(!feedback.showIfPending(renderer));  // Never touch lent build scratch.
  renderer.available = true;
  assert(feedback.showIfPending(renderer));
  assert(GUI.draws == 1);
  assert(renderer.clears == 1);
  assert(!feedback.showIfPending(renderer));  // One refresh per open.

  startSlowOpen();
  feedback.finish();  // Failure or an existing Indexing popup.
  assert(!feedback.showIfPending(renderer));

  startSlowOpen();
  BookLoadingFeedback handedOff = feedback;
  assert(handedOff.showIfPending(renderer));  // Pending feedback survives the reader handoff.
  assert(GUI.draws == 2);
  BookLoadingFeedback afterPopup = handedOff;
  assert(!afterPopup.showIfPending(renderer));

  // Indexing replaces an already visible Loading notice and cancels future Loading.
  startSlowOpen();
  feedback.showIndexing(renderer);
  assert(GUI.draws == 3);
  assert(renderer.clears == 3);
  assert(!feedback.showIfPending(renderer));

  // The reader's request right after the loader's does not refresh the same notice again.
  BookLoadingFeedback reader = feedback;
  reader.showIndexing(renderer);
  assert(GUI.draws == 3);
  assert(renderer.clears == 3);
  reader.showIndexing(renderer);  // Later builds may follow something else on screen.
  assert(GUI.draws == 4);
  assert(renderer.clears == 4);

  // Once a page has replaced the notice, the next build shows it again.
  reader.finish();
  reader.showIndexing(renderer);
  assert(GUI.draws == 5);
  assert(renderer.clears == 5);

  // Never clear a framebuffer lent to EPUB parsing, even when indexing starts.
  startSlowOpen();
  renderer.available = false;
  feedback.showIndexing(renderer);
  assert(renderer.clears == 5);
  renderer.available = true;
  assert(!feedback.showIfPending(renderer));

  // A notice can replace a page of the open book, which must not count as leaving it.
  assert(GUI.drawsOutsideReaderRefresh == 0);
  assert(!renderer.readerRefresh);
}
