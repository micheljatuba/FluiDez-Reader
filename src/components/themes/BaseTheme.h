#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "util/ReaderStatusBarConfig.h"

class GfxRenderer;
struct RecentBook;
struct BookReadingStats;
struct GlobalReadingStats;

struct Rect {
  int x;
  int y;
  int width;
  int height;

  explicit Rect(int x = 0, int y = 0, int width = 0, int height = 0) : x(x), y(y), width(width), height(height) {}
};

struct ReaderStatusBarContent {
  // Readers share one frame's sample between bars; -1 samples locally for previews/global bars.
  int batteryPercentage = -1;
  bool outsideReader = false;
  float bookProgress = 0;
  float chapterProgress = -1;
  int chapterPage = 0;
  int chapterPageCount = 0;
  int stablePage = 0;
  int stablePageCount = 0;
  const char* bookTitle = nullptr;
  const char* chapterTitle = nullptr;
  const char* timeLeftBook = nullptr;
  const char* timeLeftChapter = nullptr;
  const char* previewClock = nullptr;
  const char* autoTurnLabel = nullptr;
  bool bookmarked = false;
  bool showProgress = true;
  bool pageCountEstimated = false;
  bool darkMode = false;
  int edgePadding = 0;
  int previewOriginY = -1;
  // Optional borrowed bounds, used only during this draw call.
  const Rect* horizontalBounds = nullptr;
};

// Status-bar artwork bounds, kept in one place so the clock and battery
// percentage sit in the same spot on every screen.
namespace StatusBarMetrics {
constexpr int batteryWidth = 15;
constexpr int batteryHeight = 12;
constexpr int sideInset = 12;
}  // namespace StatusBarMetrics

struct ThemeMetrics {
  int batteryWidth;
  int batteryHeight;

  int topPadding;
  int batteryBarHeight;
  int headerHeight;
  int verticalSpacing;

  int previewPadding;
  int previewHeightPercent;

  int contentSidePadding;
  int listRowHeight;
  int listWithSubtitleRowHeight;
  // FreeInkUI screens take shape from the theme and size from UIScale.
  int listRowGap;
  int listRowRadius;
  int listInset;
  int listSidePadding;
  int listSelectionStyle;
  int listScrollWidth;
  int listScrollSide;
  bool listTitleBold;
  int headerSidePadding;
  int headerUnderlineSize;
  int headerTitleAlign;
  int headerBatterySide;
  bool headerBatteryDetached;
  int menuSpacing;

  int tabBarHeight;

  int scrollBarWidth;
  int scrollBarRightOffset;

  int homeTopPadding;
  int homeCoverHeight;
  int homeCoverTileHeight;
  int homeRecentBooksCount;
  int homeMenuTopOffset;

  int buttonHintsHeight;
  int sideButtonHintsWidth;

  int progressBarHeight;
  int progressBarMarginTop;
  int statusBarHorizontalMargin;
  int statusBarVerticalMargin;
  int keyboardKeyHeight;
  int keyboardKeySpacing;
  bool keyboardCenteredText;
  int keyboardVerticalOffset;
  int keyboardTextFieldWidthPercent;
  int keyboardWidthPercent;

  float popupTopOffsetRatio;
  int popupMarginX;
  int popupMarginY;
  int popupFrameThickness;
  int popupCornerRadius;
  bool popupTextBold;
  bool popupTextInverted;
  int popupTextBaselineOffsetY;
  int popupProgressBarHeight;
  bool popupProgressDrawOutline;
  bool popupProgressClampPercent;
  bool popupProgressFillInverted;
  bool popupProgressOutlineInverted;

  int optionPopupItemSpacing;
  int optionPopupInnerPadding;
  int optionPopupSelectionHPadding;
  int optionPopupSelectionVPadding;
  int optionPopupTitleGap;
  bool optionPopupOptionFontBold;
  int optionPopupSelectionRadius;
  bool optionPopupSelectionLight;
  bool optionPopupDrawAllRows;
  int optionPopupDialogSideMargin;
  bool optionPopupTitleSeparator;

  int textFieldHorizontalPadding;
  int textFieldNormalThickness;
  int textFieldCursorThickness;
  int textFieldLineEndOffset;
};

enum UIIcon {
  Folder,
  Text,
  Image,
  Book,
  BookmarkIcon,
  File,
  Recent,
  Settings,
  Transfer,
  Library,
  Opds,
  Wifi,
  Hotspot,
  Chart,
  BookCheck,
  Newspaper
};

// Drawing shared by every theme. Lyra adds the lists' metrics, hints and icons;
// the FluiDez themes add Home.
class BaseTheme {
 public:
  virtual ~BaseTheme() = default;

  // Component drawing methods
  void drawProgressBar(const GfxRenderer& renderer, Rect rect, size_t current, size_t total) const;
  void drawBatteryLeft(const GfxRenderer& renderer, Rect rect, uint16_t percentage, bool showPercentage = true,
                       bool foregroundBlack = true) const;  // Left aligned (reader mode)
  void drawBatteryRight(const GfxRenderer& renderer, Rect rect, uint16_t percentage, bool showPercentage = true,
                        bool foregroundBlack = true) const;  // Right aligned (UI headers)
  virtual void fillBatteryIcon(const GfxRenderer& renderer, Rect rect, uint16_t percentage,
                               bool foregroundBlack = true) const;
  // Button hint labels use three states: non-empty labels draw an active hint,
  // an empty string clears an inactive slot, and nullptr preserves the existing
  // background without drawing or registering a target.
  virtual void drawButtonHints(GfxRenderer& renderer, const char* btn1, const char* btn2, const char* btn3,
                               const char* btn4, bool allowInvertedText = false) const = 0;
  virtual void drawSideButtonHints(const GfxRenderer& renderer, const char* topBtn, const char* bottomBtn) const = 0;
  virtual int getListRowStep(bool hasSubtitle, int rowHeightScale = 1) const = 0;
  virtual int getListPageItems(int contentHeight, bool hasSubtitle, int rowHeightScale = 1) const = 0;
  virtual void drawHeader(const GfxRenderer& renderer, Rect rect, const char* title, const char* subtitle = nullptr,
                          bool readerContext = false, bool showStatus = true) const;
  virtual void drawSubHeader(const GfxRenderer& renderer, Rect rect, const char* label,
                             const char* rightLabel = nullptr) const = 0;
  virtual void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                                   int selectorIndex, bool& coverRendered, bool& coverBufferStored,
                                   bool& bufferRestored, const std::function<bool()>& storeCoverBuffer,
                                   const GlobalReadingStats* globalStats) const = 0;
  virtual void drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                              const std::function<const char*(int index)>& buttonLabel,
                              const std::function<UIIcon(int index)>& rowIcon) const = 0;
  // With preserveBackdrop, leave the popup on the display but restore the backing
  // pixels for the next redraw. Caller must own RenderLock.
  virtual Rect drawPopup(const GfxRenderer& renderer, const char* message, bool preserveBackdrop = false) const;
  virtual void drawOptionPopup(const GfxRenderer& renderer, const char* title, const std::vector<std::string>& options,
                               int selectedIndex, bool showConfirmationFooter = false,
                               const char* cancelLabel = nullptr, const char* saveLabel = nullptr,
                               bool saveFocused = false, int primaryOptionIndex = -1, const char* noteLabel = nullptr,
                               const char* noteBody = nullptr, const std::vector<bool>& disabledOptions = {},
                               int firstOptionIndex = -1, const char* secondNoteLabel = nullptr,
                               const char* secondNoteBody = nullptr) const;
  virtual void fillPopupProgress(const GfxRenderer& renderer, const Rect& layout, const int progress) const;
  // title is borrowed and must stay alive for the call; pass nullptr or "" for none.
  virtual void drawReaderStatusBar(const GfxRenderer& renderer, ReaderStatusBarPosition position,
                                   const ReaderStatusBarContent& content,
                                   const ReaderStatusBarConfig* overrideConfig = nullptr) const;
  void drawDisplayStatusBar(const GfxRenderer& renderer, int topY, const Rect* horizontalBounds = nullptr) const;
  virtual void drawHelpText(const GfxRenderer& renderer, Rect rect, const char* label) const;
  virtual void drawTextField(const GfxRenderer& renderer, Rect rect, const int textWidth, bool cursorMode = false,
                             int contentStartX = 0, int contentWidth = 0) const;
  virtual bool showsFileIcons() const { return false; }
  // How many leading Home books need a cover thumbnail; negative means all.
  // Typographic layouts return less so Home skips SD image work entirely.
  virtual int homeCoverBookLimit() const { return -1; }

  // Shared constants and helpers for battery drawing (used by all themes)
  static constexpr int batteryPercentSpacing = 4;
  static void drawBatteryOutline(const GfxRenderer& renderer, int x, int y, int battWidth, int rectHeight,
                                 bool foregroundBlack = true);
  static void drawBatteryLightningBolt(const GfxRenderer& renderer, int boltX, int boltY, bool foregroundBlack = false);
};
