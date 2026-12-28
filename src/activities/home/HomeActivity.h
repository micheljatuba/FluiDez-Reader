#pragma once
#include <HalDisplay.h>

#include <string>
#include <utility>
#include <vector>

#include "./FileBrowserActivity.h"
#include "QuickActions.h"
#include "activities/Activity.h"
#include "activities/reader/BookReadingStats.h"
#include "activities/reader/GlobalReadingStats.h"
#include "components/OptionPopup.h"
#include "util/ButtonNavigator.h"

struct RecentBook;
struct Rect;

class HomeActivity final : public Activity {
 public:
  // Must cover the largest Home book set (Fluxo and Estante), asserted in .cpp.
  static constexpr int kMaxHomeBooks = 6;

 private:
  ButtonNavigator buttonNavigator;
  int selectorIndex = 0;
  // Book the menu items refer to: the one Home was entered from.
  int menuBookIndex = 0;
  bool recentsLoading = false;
  bool recentsLoaded = false;
  // Silent restarts keep the panel's previous frame. The first Home paint may
  // need a clean waveform so X4 panels do not diff against a WiFi screen.
  HalDisplay::RefreshMode initialRefreshMode = HalDisplay::FAST_REFRESH;
  bool hasReadingStats = false;
  bool hasBookmarks = false;
  bool hasClippings = false;
  bool hasOpdsServers = false;
  bool hasNewsFeeds = false;
  // Newest News edition (FluiDez themes show its status on Home).
  std::string latestNewsEdition;
  // NewsBackgroundUpdate::generation() of the status on screen.
  uint32_t newsGeneration = 0;
  bool homeBookActionsLongPressHandled = false;
  // Cover under the finger when the current touch started.
  int homeTouchDownCoverIndex = -1;
  bool quickActionsLongPowerHandled = false;
  bool coverRendered = false;      // Track if cover has been rendered once
  bool coverBufferStored = false;  // Track if cover buffer is stored
  // Cached cover pixels already include Dark Mode's image-polarity correction.
  // They must be redrawn rather than reused when the output polarity changes.
  bool coverBufferInverted = false;
  // Home can be entered while Back is still held (e.g. leaving Settings with
  // Back): ignore that stale release until a fresh press is seen here.
  bool backPressSeen = false;
  OptionPopup quickActionsPopup;
  uint8_t* coverBuffer = nullptr;  // HomeActivity's own buffer for cover image
  size_t coverBufferSize = 0;      // Bytes allocated to coverBuffer
  // Logical rect last passed to drawRecentBookCover. The cover snapshot only
  // needs to cover this region, not the entire framebuffer, so we cache the
  // tile instead of all 48 KB. Set in render() before the call.
  int coverRectX = 0;
  int coverRectY = 0;
  int coverRectW = 0;
  int coverRectH = 0;
  float currentBookProgressPercent = -1.0f;
  BookReadingStats currentBookStats;
  GlobalReadingStats globalStats;
  GlobalReadingStats allDevicesGlobalStats;
  bool showAllDevicesStats = false;

  uint8_t themeBeforeFrontlightPanel = 0;
  uint8_t scaleBeforeFrontlightPanel = 0;

  std::vector<RecentBook> recentBooks;
  const HomeMenuItem initialMenuItem;
  std::string initialBookPath;

  void onSelectBook(const std::string& path);
  void onFileBrowserOpen();
  void onContinueReading();
  void onLibraryOpen();
  void onSettingsOpen();
  void onFileTransferOpen();
  void onOpdsBrowserOpen();
  void onNewsOpen();
  void onNewsRowTapped();
  void updateNews();
  void loadNewsStatus();
  void onReadingStatsOpen();
  void onSavedItemsOpen();

  int getMenuItemCount() const;
  bool storeCoverBuffer();    // Store frame buffer for cover image
  bool restoreCoverBuffer();  // Restore frame buffer from stored cover
  void freeCoverBuffer();     // Free the stored cover buffer
  void invalidateCoverCache();
  void invalidatePolarityMismatchedCaches();
  int getHighlightedBookIndex() const;
  int getVisibleRecentBookCount() const;
  bool handleHomeBookActionsLongPress(int visibleBookCount);
  void showHomeBookActions(int bookIndex, bool openedWithConfirm);
  void loadHomeBookData();
  void updateHighlightedBookContext();
  void loadRecentBooks(int maxBooks);
  void loadRecentCovers(int coverHeight);

 public:
  explicit HomeActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                        HomeMenuItem initialMenuItemValue = HomeMenuItem::NONE,
                        HalDisplay::RefreshMode initialRefreshModeValue = HalDisplay::FAST_REFRESH,
                        std::string initialBookPathValue = {})
      : Activity("Home", renderer, mappedInput),
        initialRefreshMode(initialRefreshModeValue),
        initialMenuItem(initialMenuItemValue),
        initialBookPath(std::move(initialBookPathValue)) {}
  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool isHomeActivity() const override { return true; }
#ifdef SIMULATOR
  int simulatorSelectableCount() const { return getMenuItemCount(); }
#endif
  bool allowPowerAsConfirmInReaderMode() const override { return quickActionsPopup.isActive(); }
  bool blocksGlobalInput() const override { return quickActionsPopup.isActive(); }
  bool handleShortcutAction(FluiDezSettings::SHORT_PWRBTN action) override;
  std::string getCurrentBookPath() const override;
  std::string getCurrentBookTitle() const override;
  std::unique_ptr<Activity> createFrontlightReadingStatsActivity() override;
  void onFrontlightPanelOpened() override;
  void onFrontlightPanelClosed() override;
};
