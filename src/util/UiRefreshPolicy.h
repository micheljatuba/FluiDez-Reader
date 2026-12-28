#pragma once

// Decides when a menu screen needs a clean refresh. Fast e-ink refreshes leave
// a faint shadow of what they replace; books clear it on their own cycle, but
// menus used to refresh fast forever, so the shadows of a book's pages and of
// earlier menus stayed on Home.
class UiRefreshPolicy {
 public:
  // Call when a full screen is about to replace another. readerScreen is true
  // while a book is open, cleanEvery is the reader's "refresh frequency".
  // Returns true when that screen should be drawn with a clean refresh.
  bool onScreenChange(const bool readerScreen, const int cleanEvery) {
    if (readerScreen) {
      leavingReader = true;
      fastScreens = 0;
      return false;
    }
    ++fastScreens;
    if (!leavingReader && fastScreens < cleanEvery) return false;
    leavingReader = false;
    fastScreens = 0;
    return true;
  }

 private:
  bool leavingReader = false;
  int fastScreens = 0;
};
