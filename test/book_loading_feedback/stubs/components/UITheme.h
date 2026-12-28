#pragma once
#include <GfxRenderer.h>

#include <cassert>
struct TestTheme {
  int draws = 0;
  int drawsOutsideReaderRefresh = 0;
  void drawPopup(GfxRenderer& renderer, const char*) {
    assert(!renderer.hasOldNotice);
    renderer.hasOldNotice = true;
    ++draws;
    if (!renderer.readerRefresh) ++drawsOutsideReaderRefresh;
  }
};
extern TestTheme GUI;
