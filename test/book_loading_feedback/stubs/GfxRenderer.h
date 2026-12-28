#pragma once
struct HalDisplay {
  enum RefreshMode { FAST_REFRESH };
};
class GfxRenderer {
 public:
  bool available = true;
  int clears = 0;
  bool hasOldNotice = true;
  void clearScreen() {
    ++clears;
    hasOldNotice = false;
  }
  bool hasFrameBuffer() const { return available; }
  mutable bool readerRefresh = false;
  void setReaderRefresh(bool reading, bool = false) const { readerRefresh = reading; }
  void displayBuffer(HalDisplay::RefreshMode) const {}
};
