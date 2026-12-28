#include "HomeActivity.h"

#include <Epub.h>
#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalClock.h>
#include <HalDisplay.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Memory.h>
#include <NewsHistory.h>
#include <Xtc.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "../reader/BookReadingStats.h"
#include "../reader/BookStatsActivity.h"
#include "../reader/BookStatsTracking.h"
#include "../reader/ReadingStatsUtils.h"
#include "BookActions.h"
#include "BookmarkStore.h"
#include "ClippingStore.h"
#include "FileBrowserActionActivity.h"
#include "FluiDezSettings.h"
#include "FluiDezState.h"
#include "GlobalActions.h"
#include "MappedInputManager.h"
#include "NewsStore.h"
#include "OpdsServerStore.h"
#include "RecentBookProgress.h"
#include "RecentBooksStore.h"
#include "SavedItemsHomeActivity.h"
#include "activities/util/ConfirmationActivity.h"
#include "activities/util/OptionSelectionActivity.h"
#include "components/TouchRegistry.h"
#include "components/UITheme.h"
#include "components/themes/fluidez/FluiDezTheme.h"
#include "news/NewsBackgroundUpdate.h"

namespace {
constexpr unsigned long HOME_BOOK_ACTIONS_LONG_PRESS_MS = 1000;

enum class HomeMenuAction {
  BrowseFiles,
  Library,
  OpdsBrowser,
  News,
  ReadingStats,
  Bookmarks,
  FileTransfer,
  Settings,
};

struct HomeMenuEntry {
  const char* label;
  UIIcon icon;
  HomeMenuAction action;
};

struct HomeMenuEntries {
  static constexpr int kCapacity = 8;
  std::array<HomeMenuEntry, kCapacity> entries{};
  int count = 0;

  void push(const HomeMenuEntry& entry) {
    if (count >= kCapacity) return;
    entries[count++] = entry;
  }

  int size() const { return count; }

  const HomeMenuEntry& operator[](int index) const { return entries[index]; }
};

bool hasAnyBookStats(const BookReadingStats& stats) {
  return stats.sessionCount > 0 || stats.totalReadingSeconds > 0 || stats.totalPagesTurned > 0 || stats.isCompleted ||
         stats.startDate.isValid() || stats.finishedDate.isValid();
}

bool hasAnyGlobalStats(const GlobalReadingStats& stats) {
  return stats.totalSessions > 0 || stats.totalReadingSeconds > 0 || stats.totalPagesTurned > 0 ||
         stats.completedBooks > 0 || stats.displayLongestReadingStreak() > 0;
}

std::string getRecentBookCachePath(const RecentBook& book) {
  if (FsHelpers::hasEpubExtension(book.path)) {
    return Epub::resolveCachePathForFilePath(book.path, "/.crosspoint");
  }
  if (FsHelpers::hasXtcExtension(book.path)) {
    return "/.crosspoint/xtc_" + std::to_string(std::hash<std::string>{}(book.path));
  }
  if (FsHelpers::hasTxtExtension(book.path) || FsHelpers::hasMarkdownExtension(book.path)) {
    return "/.crosspoint/txt_" + std::to_string(std::hash<std::string>{}(book.path));
  }
  return "";
}

BookReadingStats visibleRecentBookStats(const RecentBook& book, BookReadingStats stats) {
  const std::string cachePath = getRecentBookCachePath(book);
  if (!BookStatsTracking::isEnabled(cachePath)) {
    BookReadingStats paceOnly;
    paceOnly.avgSecondsPerForwardPage = stats.avgSecondsPerForwardPage;
    paceOnly.paceSampleCount = stats.paceSampleCount;
    paceOnly.estimatedTimeLeftSeconds = stats.estimatedTimeLeftSeconds;
    return paceOnly;
  }
  return stats;
}

BookReadingStats loadRecentBookStats(const RecentBook& book) {
  if (!FsHelpers::hasEpubExtension(book.path) && !FsHelpers::hasXtcExtension(book.path)) {
    return BookReadingStats{};
  }

  return visibleRecentBookStats(book, BookReadingStats::load(getRecentBookCachePath(book)));
}

// Home shows several books at once, so EPUB progress comes from the percentage the reader
// caches instead of opening each EPUB; other formats read their small progress files.
float loadRecentBookProgress(const RecentBook& book) {
  return FsHelpers::hasEpubExtension(book.path) ? RecentBookProgress::loadCachedEpubPercent(book)
                                                : RecentBookProgress::loadPercent(book);
}

void updateRecentBookCover(const RecentBook& book) {
  if (!RECENT_BOOKS.updateBook(book.path, book.title, book.author, book.coverBmpPath, book.coverState)) {
    LOG_ERR("HOME", "failed to update recent book metadata: %s", book.path.c_str());
  }
}

void markCoverMissing(RecentBook& book) {
  book.coverBmpPath.clear();
  book.coverState = RecentBook::CoverState::Missing;
  updateRecentBookCover(book);
}

// Covers whose thumbnail could not be made since the device started. Trying
// again on every visit to Home showed the loading popup and repainted the
// screen three times for nothing; the next start tries again.
bool thumbnailFailedBefore(const std::string& bookPath, const bool failedNow = false) {
  static std::array<size_t, 8> failed{};
  static size_t next = 0;
  const size_t hash = std::hash<std::string>{}(bookPath);
  if (std::find(failed.begin(), failed.end(), hash) != failed.end()) return true;
  if (failedNow) {
    failed[next] = hash;
    next = (next + 1) % failed.size();
  }
  return failedNow;
}

bool hasThumbnailPlaceholder(const std::string& coverBmpPath) {
  return coverBmpPath.find("[WIDTH]") != std::string::npos || coverBmpPath.find("[HEIGHT]") != std::string::npos;
}

std::string getReusableCoverPath(const RecentBook& book) {
  if (FsHelpers::hasEpubExtension(book.path)) {
    return Epub(book.path, "/.crosspoint").getThumbBmpPath();
  }
  if (FsHelpers::hasXtcExtension(book.path)) {
    return Xtc(book.path, "/.crosspoint").getThumbBmpPath();
  }
  return book.coverBmpPath;
}

bool ensureReusableCoverPath(RecentBook& book) {
  if (book.coverState == RecentBook::CoverState::Missing || hasThumbnailPlaceholder(book.coverBmpPath)) {
    return false;
  }

  const std::string reusablePath = getReusableCoverPath(book);
  if (reusablePath.empty() || reusablePath == book.coverBmpPath) {
    return false;
  }

  book.coverBmpPath = reusablePath;
  updateRecentBookCover(book);
  return true;
}

// What the News row says about the last update instead of the edition's date.
std::optional<StrId> newsStatusLabel(const NewsBackgroundUpdate::Status status) {
  switch (status) {
    case NewsBackgroundUpdate::Status::Running:
      return StrId::STR_NEWS_UPDATING_BACKGROUND;
    case NewsBackgroundUpdate::Status::NothingNew:
      return StrId::STR_NEWS_NOTHING_NEW;
    case NewsBackgroundUpdate::Status::NoArticles:
      return StrId::STR_NEWS_EMPTY;
    case NewsBackgroundUpdate::Status::NoWifi:
      return StrId::STR_NEWS_NO_WIFI;
    case NewsBackgroundUpdate::Status::Failed:
      return StrId::STR_UPDATE_FAILED;
    case NewsBackgroundUpdate::Status::Idle:
    case NewsBackgroundUpdate::Status::Ready:
      break;
  }
  return std::nullopt;
}

const char* savedItemsLabel(bool hasBookmarks, bool hasClippings) {
  if (hasBookmarks && hasClippings) return tr(STR_BOOKMARKS_AND_CLIPPINGS);
  if (hasClippings) return tr(STR_CLIPPINGS);
  return tr(STR_BOOKMARKS);
}

HomeMenuEntries buildHomeMenuItems(bool hasOpdsServers, bool hasNewsFeeds, bool hasReadingStats, bool hasBookmarks,
                                   bool hasClippings) {
  HomeMenuEntries items;
  items.push({tr(STR_BROWSE_FILES), Folder, HomeMenuAction::BrowseFiles});
  items.push({tr(STR_LIBRARY), Library, HomeMenuAction::Library});

  if (hasOpdsServers) {
    items.push({tr(STR_OPDS_BROWSER), Opds, HomeMenuAction::OpdsBrowser});
  }
  if (hasNewsFeeds) {
    items.push({tr(STR_NEWS), Newspaper, HomeMenuAction::News});
  }
  if (hasReadingStats) {
    items.push({tr(STR_READING_STATS), Chart, HomeMenuAction::ReadingStats});
  }
  if (hasBookmarks || hasClippings) {
    items.push({savedItemsLabel(hasBookmarks, hasClippings), BookmarkIcon, HomeMenuAction::Bookmarks});
  }

  items.push({tr(STR_FILE_TRANSFER), Transfer, HomeMenuAction::FileTransfer});
  items.push({tr(STR_SETTINGS_TITLE), Settings, HomeMenuAction::Settings});
  return items;
}

// Position of the item Home was asked to focus, or -1 for none.
int findInitialMenuIndex(const HomeMenuEntries& items, const HomeMenuItem item) {
  HomeMenuAction action = HomeMenuAction::BrowseFiles;
  switch (item) {
    case HomeMenuItem::FILE_BROWSER:
      break;
    case HomeMenuItem::LIBRARY:
      action = HomeMenuAction::Library;
      break;
    case HomeMenuItem::OPDS_BROWSER:
      action = HomeMenuAction::OpdsBrowser;
      break;
    case HomeMenuItem::FILE_TRANSFER:
      action = HomeMenuAction::FileTransfer;
      break;
    case HomeMenuItem::SETTINGS_MENU:
      action = HomeMenuAction::Settings;
      break;
    case HomeMenuItem::NONE:
    default:
      return -1;
  }
  for (int i = 0; i < items.size(); ++i) {
    if (items[i].action == action) return i;
  }
  return -1;
}
}  // namespace

static_assert(HomeActivity::kMaxHomeBooks >= FluiDezMetrics::fluxo.homeRecentBooksCount &&
                  HomeActivity::kMaxHomeBooks >= FluiDezMetrics::cards.homeRecentBooksCount &&
                  HomeActivity::kMaxHomeBooks >= FluiDezMetrics::shelf.homeRecentBooksCount,
              "kMaxHomeBooks must cover every Home layout");

int HomeActivity::getMenuItemCount() const {
  return getVisibleRecentBookCount() +
         buildHomeMenuItems(hasOpdsServers, hasNewsFeeds, hasReadingStats, hasBookmarks, hasClippings).size();
}

void HomeActivity::loadRecentBooks(int maxBooks) {
  recentBooks.clear();
  const auto& books = RECENT_BOOKS.getBooks();
  recentBooks.reserve(std::min(static_cast<int>(books.size()), maxBooks));

  // Continue Reading keeps the most recent book first; pinned books follow it.
  RecentBooksStore::DisplayOrder order{};
  const size_t orderCount = RECENT_BOOKS.getDisplayOrder(/*keepMostRecentFirst=*/true, order);
  for (size_t i = 0; i < orderCount; ++i) {
    // Limit to maximum number of recent books
    if (recentBooks.size() >= maxBooks) {
      break;
    }

    RecentBook book = books[order[i]];
    if (RecentBooksStore::isMissing(book)) {
      continue;
    }

    ensureReusableCoverPath(book);
    recentBooks.push_back(book);
  }
}

void HomeActivity::loadRecentCovers(int coverHeight) {
  recentsLoading = true;
  bool showingLoading = false;
  Rect popupRect;
  // Every thumbnail generation path shows progress before its ZIP/image work.
  auto showLoadingProgress = [&](const int value) {
    if (!showingLoading) {
      showingLoading = true;
      // Thumbnail generation may need a 32 KB contiguous inflate buffer. The
      // Home cover snapshot is only a redraw cache, so release it before ZIP
      // work. Keep it when every thumbnail already exists: navigation can then
      // restore the cover from RAM instead of decoding it from SD again.
      if (coverBuffer) {
        freeCoverBuffer();
        coverRendered = false;
      }
      popupRect = GUI.drawPopup(renderer, tr(STR_LOADING_POPUP));
    }
    GUI.fillPopupProgress(renderer, popupRect, std::clamp(value, 0, 100));  // refreshes the panel itself
  };

  const int progressIncrement = 90 / static_cast<int>(std::max<size_t>(1, recentBooks.size()));

  // Typographic layouts show fewer covers than books; skip thumbnail work for the rest.
  const int coverBookLimit = GUI.homeCoverBookLimit();
  const size_t coverBookCount =
      coverBookLimit < 0 ? recentBooks.size() : std::min(recentBooks.size(), static_cast<size_t>(coverBookLimit));

  int progress = 0;
  for (size_t bookIdx = 0; bookIdx < coverBookCount; ++bookIdx) {
    RecentBook& book = recentBooks[bookIdx];
    if (!Storage.exists(book.path.c_str())) {
      progress++;
      continue;
    }
    ensureReusableCoverPath(book);
    if (!book.coverBmpPath.empty()) {
      const std::string coverPath = UITheme::getCoverThumbPath(book.coverBmpPath, coverHeight);
      if ((coverPath.empty() || !Storage.exists(coverPath.c_str())) && !thumbnailFailedBefore(book.path)) {
        if (FsHelpers::hasEpubExtension(book.path)) {
          Epub epub(book.path, "/.crosspoint");
          showLoadingProgress(10 + progress * progressIncrement);
          if (!epub.load(true, true, Epub::XLocationLoadMode::Skip)) {
            LOG_ERR("HOME", "failed to load EPUB cache for thumb generation: %s", book.path.c_str());
            thumbnailFailedBefore(book.path, true);
            coverRendered = false;
            requestUpdate();
            progress++;
            continue;
          }
          if (!epub.generateThumbBmp(0, coverHeight, &renderer, SETTINGS.getReaderFontId())) {
            if (epub.hasCoverImage()) {
              LOG_ERR("HOME", "failed to make cover thumbnail: %s", book.path.c_str());
              thumbnailFailedBefore(book.path, true);
            } else {
              markCoverMissing(book);
            }
          }
          coverRendered = false;
          requestUpdate();
        } else if (FsHelpers::hasXtcExtension(book.path)) {
          Xtc xtc(book.path, "/.crosspoint");
          if (xtc.load()) {
            showLoadingProgress(10 + progress * progressIncrement);
            if (!xtc.generateThumbBmp(coverHeight)) thumbnailFailedBefore(book.path, true);
            coverRendered = false;
            requestUpdate();
          }
        }
      }
    }
    progress++;
  }

  recentsLoaded = true;
  recentsLoading = false;
}

void HomeActivity::onEnter() {
  Activity::onEnter();
  // A Confirm still held from the previous screen (a reader long-press that
  // returned Home) must not reach the book actions; wait for its release.
  homeBookActionsLongPressHandled = mappedInput.isPressed(MappedInputManager::Button::Confirm);

  hasOpdsServers = OPDS_STORE.hasServers();
  // Only the flag is needed here; the feed list is read again by the update.
  hasNewsFeeds = NEWS_STORE.hasFeeds();
  NEWS_STORE.release();

  // Check if any books have bookmarks (directory scan only, no file parsing)
  hasBookmarks = BookmarkStore::hasAnyBookmarks();
  hasClippings = ClippingStore::hasAnyClippings();

  selectorIndex = 0;
  menuBookIndex = 0;
  backPressSeen = false;

  RECENT_BOOKS.ensureLoaded();
  loadRecentBooks(std::min(kMaxHomeBooks, UITheme::getInstance().getMetrics().homeRecentBooksCount));

  const auto selectInitialBook = [this](const std::string& path) {
    if (path.empty()) {
      return false;
    }

    for (int i = 0; i < static_cast<int>(recentBooks.size()); ++i) {
      if (recentBooks[i].path == path) {
        selectorIndex = i;
        menuBookIndex = i;
        return true;
      }
    }
    return false;
  };

  if (!selectInitialBook(initialBookPath)) {
    selectInitialBook(APP_STATE.openEpubPath);
  }

  globalStats = GlobalReadingStats::load();
  showAllDevicesStats = GlobalReadingStats::hasSyncedStats();
  allDevicesGlobalStats = showAllDevicesStats ? GlobalReadingStats::loadAggregated(globalStats) : globalStats;
  loadHomeBookData();
  updateHighlightedBookContext();

  if (initialMenuItem != HomeMenuItem::NONE) {
    const int menuIndex = findInitialMenuIndex(
        buildHomeMenuItems(hasOpdsServers, hasNewsFeeds, hasReadingStats, hasBookmarks, hasClippings), initialMenuItem);
    if (menuIndex >= 0) selectorIndex = getVisibleRecentBookCount() + menuIndex;
  }

  requestUpdate();
}

int HomeActivity::getHighlightedBookIndex() const {
  if (recentBooks.empty()) {
    return -1;
  }

  const int visibleBookCount = getVisibleRecentBookCount();
  const int highlightedBookIdx = (selectorIndex < visibleBookCount) ? selectorIndex : menuBookIndex;
  return std::clamp(highlightedBookIdx, 0, visibleBookCount - 1);
}

int HomeActivity::getVisibleRecentBookCount() const {
  return std::min(static_cast<int>(recentBooks.size()), UITheme::getInstance().getMetrics().homeRecentBooksCount);
}

void HomeActivity::loadHomeBookData() {
  FluiDezTheme::clearHomeData();
  // The layouts paint every visible book's progress; load it once here so
  // render never touches the SD card for text.
  const int count = std::min(static_cast<int>(recentBooks.size()), FluiDezTheme::kMaxHomeBooks);
  for (int i = 0; i < count; ++i) {
    FluiDezTheme::setHomeBookProgress(i, loadRecentBookProgress(recentBooks[i]));
  }
  if (!recentBooks.empty()) FluiDezTheme::setLeadBookStats(loadRecentBookStats(recentBooks.front()));
  loadNewsStatus();
}

void HomeActivity::loadNewsStatus() {
  const NewsBackgroundUpdate& update = NewsBackgroundUpdate::instance();
  newsGeneration = update.generation();
  latestNewsEdition = hasNewsFeeds ? NewsStore::latestEditionPath() : std::string();
  FluiDezTheme::setHomeNews(hasNewsFeeds, news::editionDay(latestNewsEdition), newsStatusLabel(update.status()));
}

// Holding a Home cover, or Confirm on the selected book, opens its book actions (pin, finished, remove).
bool HomeActivity::handleHomeBookActionsLongPress(const int visibleBookCount) {
  if (homeBookActionsLongPressHandled) {
    if (!mappedInput.isPressed(MappedInputManager::Button::Confirm)) {
      homeBookActionsLongPressHandled = false;
    }
    return true;
  }
  if (visibleBookCount <= 0) {
    return false;
  }

  int downX = 0;
  int downY = 0;
  if (mappedInput.wasScreenTouchDown(downX, downY)) {
    int coverIndex = -1;
    homeTouchDownCoverIndex =
        TouchRegistry::getInstance().hitTest(downX, downY, TouchRegistry::Cover, coverIndex) ? coverIndex : -1;
  } else if (mappedInput.wasScreenTouchReleased()) {
    homeTouchDownCoverIndex = -1;
  }

  int touchX = 0;
  int touchY = 0;
  int coverUnderFinger = -1;
  if (homeTouchDownCoverIndex >= 0 && homeTouchDownCoverIndex < visibleBookCount &&
      mappedInput.isScreenTouchLongPress(touchX, touchY, HOME_BOOK_ACTIONS_LONG_PRESS_MS) &&
      TouchRegistry::getInstance().hitTest(touchX, touchY, TouchRegistry::Cover, coverUnderFinger)) {
    const int bookIndex = homeTouchDownCoverIndex;
    homeTouchDownCoverIndex = -1;
    mappedInput.suppressCurrentTouchContact();
    homeBookActionsLongPressHandled = true;
    showHomeBookActions(bookIndex, /*openedWithConfirm=*/false);
    return true;
  }

  if (selectorIndex >= 0 && selectorIndex < visibleBookCount &&
      mappedInput.isPressed(MappedInputManager::Button::Confirm) &&
      mappedInput.getHeldTime() >= HOME_BOOK_ACTIONS_LONG_PRESS_MS) {
    homeBookActionsLongPressHandled = true;
    showHomeBookActions(selectorIndex, /*openedWithConfirm=*/true);
    return true;
  }
  return false;
}

void HomeActivity::showHomeBookActions(const int bookIndex, const bool openedWithConfirm) {
  if (bookIndex < 0 || bookIndex >= static_cast<int>(recentBooks.size())) {
    homeBookActionsLongPressHandled = false;
    return;
  }

  const RecentBook book = recentBooks[bookIndex];
  const bool pinned = RECENT_BOOKS.isPinned(book.path);
  std::vector<FileBrowserActionActivity::MenuItem> items;
  items.reserve(3);
  items.push_back({pinned ? FileBrowserAction::UnpinBook : FileBrowserAction::PinBook,
                   pinned ? StrId::STR_UNPIN_BOOK : StrId::STR_PIN_BOOK});
  if (FsHelpers::hasEpubExtension(book.path) || FsHelpers::hasXtcExtension(book.path)) {
    items.push_back({FileBrowserAction::ToggleCompleted,
                     BookActions::isBookCompleted(book.path) ? StrId::STR_MARK_UNFINISHED : StrId::STR_MARK_FINISHED});
  }
  items.push_back({FileBrowserAction::RemoveFromRecents, StrId::STR_REMOVE_FROM_RECENTS_ACTION});

  // Home is rebuilt after a change so the cover snapshot and progress reload.
  startActivityForResult(
      std::make_unique<FileBrowserActionActivity>(renderer, mappedInput, book.title, std::move(items),
                                                  openedWithConfirm),
      [this, book](const ActivityResult& result) {
        homeBookActionsLongPressHandled = false;
        const auto* actionResult = result.isCancelled ? nullptr : std::get_if<FileBrowserActionResult>(&result.data);
        if (actionResult == nullptr) {
          requestUpdate();
          return;
        }

        switch (static_cast<FileBrowserAction>(actionResult->action)) {
          case FileBrowserAction::PinBook:
          case FileBrowserAction::UnpinBook:
            if (BookActions::setRecentBookPinned(
                    renderer, book.path,
                    static_cast<FileBrowserAction>(actionResult->action) == FileBrowserAction::PinBook)) {
              activityManager.goHome();
              return;
            }
            break;
          case FileBrowserAction::ToggleCompleted: {
            bool completed = false;
            if (BookActions::toggleBookCompleted(book.path, book.title, completed)) {
              BookActions::drawToast(renderer, completed ? tr(STR_MARKED_FINISHED) : tr(STR_MARKED_UNFINISHED));
              delay(1000);
              activityManager.goHome();
              return;
            }
            break;
          }
          case FileBrowserAction::RemoveFromRecents:
            startActivityForResult(
                std::make_unique<ConfirmationActivity>(renderer, mappedInput, tr(STR_REMOVE_FROM_RECENTS), book.title),
                [this, path = book.path](const ActivityResult& confirmation) {
                  if (!confirmation.isCancelled && RECENT_BOOKS.removeByPath(path)) {
                    activityManager.goHome();
                    return;
                  }
                  requestUpdate();
                });
            return;
          default:
            break;
        }
        requestUpdate();
      });
}

std::string HomeActivity::getCurrentBookPath() const {
  const int idx = getHighlightedBookIndex();
  return idx >= 0 ? recentBooks[idx].path : std::string{};
}

std::string HomeActivity::getCurrentBookTitle() const {
  const int idx = getHighlightedBookIndex();
  return idx >= 0 ? recentBooks[idx].title : std::string{};
}

std::unique_ptr<Activity> HomeActivity::createFrontlightReadingStatsActivity() {
  const std::string path = APP_STATE.openEpubPath;
  const bool validEpub = FsHelpers::hasEpubExtension(path) && Storage.exists(path.c_str());
  std::string title = tr(STR_READING_STATS);
  float progress = -1.0f;
  if (validEpub) {
    const auto recent = std::find_if(recentBooks.begin(), recentBooks.end(),
                                     [&path](const RecentBook& book) { return book.path == path; });
    if (recent != recentBooks.end()) {
      title = recent->title;
      progress = RecentBookProgress::loadCachedEpubPercent(*recent);
    } else {
      const size_t slash = path.find_last_of('/');
      title = slash == std::string::npos ? path : path.substr(slash + 1);
    }
  }
  const std::string cachePath = validEpub ? Epub::cachePathForFilePath(path, "/.crosspoint") : std::string{};
  const bool showBookStats = validEpub && BookStatsTracking::isEnabled(cachePath);
  const BookReadingStats bookStats = showBookStats ? BookReadingStats::load(cachePath) : BookReadingStats{};
  if (!SETTINGS.shouldTrackReadingStats()) return {};
  if (!showBookStats) {
    title = tr(STR_READING_STATS);
    progress = -1.0f;
  }
  const GlobalReadingStats deviceStats = GlobalReadingStats::load();
  if (GlobalReadingStats::hasSyncedStats()) {
    return makeUniqueNoThrow<BookStatsActivity>(renderer, mappedInput, title, showBookStats ? cachePath : std::string{},
                                                bookStats, progress, false, 0, deviceStats,
                                                GlobalReadingStats::loadAggregated(deviceStats));
  }
  return makeUniqueNoThrow<BookStatsActivity>(renderer, mappedInput, title, showBookStats ? cachePath : std::string{},
                                              bookStats, progress, false, 0, deviceStats);
}

void HomeActivity::onFrontlightPanelOpened() {
  themeBeforeFrontlightPanel = SETTINGS.uiTheme;
  scaleBeforeFrontlightPanel = SETTINGS.uiScale;
  // Save the selection before changed theme metrics can reinterpret its index.
  initialBookPath = getCurrentBookPath();
}

void HomeActivity::onFrontlightPanelClosed() {
  if (themeBeforeFrontlightPanel != SETTINGS.uiTheme || scaleBeforeFrontlightPanel != SETTINGS.uiScale) {
    // Drawer Settings keeps Home alive. Recreate its theme-specific controls,
    // cover snapshots and thumbnail loading state through the normal lifecycle.
    // ActivityManager owns the replacement; its heavy caches allocate onEnter,
    // after the outgoing Home has released its buffers in onExit.
    auto home = makeUniqueNoThrow<HomeActivity>(renderer, mappedInput, HomeMenuItem::NONE, HalDisplay::FAST_REFRESH,
                                                initialBookPath);
    if (home) {
      activityManager.replaceActivity(std::move(home));
      return;
    }
    LOG_ERR("HOME", "Cannot rebuild Home after theme or UI scale change");
  }
  globalStats = GlobalReadingStats::load();
  showAllDevicesStats = GlobalReadingStats::hasSyncedStats();
  allDevicesGlobalStats = showAllDevicesStats ? GlobalReadingStats::loadAggregated(globalStats) : globalStats;
  updateHighlightedBookContext();
  requestUpdate();
}

void HomeActivity::updateHighlightedBookContext() {
  currentBookStats = BookReadingStats{};
  currentBookProgressPercent = -1.0f;

  const int idx = getHighlightedBookIndex();
  if (idx >= 0) {
    currentBookStats = loadRecentBookStats(recentBooks[idx]);
    currentBookProgressPercent = loadRecentBookProgress(recentBooks[idx]);
  }

  hasReadingStats =
      SETTINGS.shouldTrackReadingStats() && (hasAnyBookStats(currentBookStats) || hasAnyGlobalStats(globalStats) ||
                                             (showAllDevicesStats && hasAnyGlobalStats(allDevicesGlobalStats)));
}

void HomeActivity::onExit() {
  Activity::onExit();

  freeCoverBuffer();
  NewsBackgroundUpdate::instance().acknowledge();
}

bool HomeActivity::storeCoverBuffer() {
  // render() must have already set the cover rect; without it we'd be back to
  // cloning the whole framebuffer.
  if (coverRectW <= 0 || coverRectH <= 0) return false;
  freeCoverBuffer();
  const size_t needed = renderer.getRegionByteSize(coverRectX, coverRectY, coverRectW, coverRectH);
  if (needed == 0) return false;
  if (ESP.getFreeHeap() < needed || ESP.getMaxAllocHeap() < needed) {
    LOG_DBG("HOME", "Skipping cover buffer cache (%zu bytes, free=%u, maxAlloc=%u)", needed, ESP.getFreeHeap(),
            ESP.getMaxAllocHeap());
    return false;
  }
  coverBuffer = static_cast<uint8_t*>(malloc(needed));
  if (!coverBuffer) {
    LOG_ERR("HOME", "OOM: cover buffer (%u bytes)", (unsigned)needed);
    return false;
  }
  coverBufferSize = needed;
  if (!renderer.copyRegionToBuffer(coverRectX, coverRectY, coverRectW, coverRectH, coverBuffer, coverBufferSize)) {
    free(coverBuffer);
    coverBuffer = nullptr;
    coverBufferSize = 0;
    return false;
  }
  coverBufferInverted = SETTINGS.screenInverted != 0;
  return true;
}

bool HomeActivity::restoreCoverBuffer() {
  if (!coverBuffer || coverRectW <= 0 || coverRectH <= 0) return false;
  return renderer.copyBufferToRegion(coverRectX, coverRectY, coverRectW, coverRectH, coverBuffer, coverBufferSize);
}

void HomeActivity::freeCoverBuffer() {
  if (coverBuffer) {
    free(coverBuffer);
    coverBuffer = nullptr;
  }
  coverBufferSize = 0;
  coverBufferStored = false;
}

void HomeActivity::invalidateCoverCache() {
  coverRendered = false;
  freeCoverBuffer();
}

void HomeActivity::invalidatePolarityMismatchedCaches() {
  const bool darkModeEnabled = SETTINGS.screenInverted != 0;
  if (coverBufferStored && coverBufferInverted != darkModeEnabled) {
    invalidateCoverCache();
  }
}

void HomeActivity::loop() {
  if (quickActionsLongPowerHandled) {
    if (!mappedInput.isPressed(MappedInputManager::Button::Power)) {
      quickActionsLongPowerHandled = false;
    }
    return;
  }

  if (SETTINGS.longPwrBtn == FluiDezSettings::SHORT_PWRBTN::QUICK_ACTIONS &&
      mappedInput.isPressed(MappedInputManager::Button::Power) &&
      mappedInput.getHeldTime() >= SETTINGS.getPowerButtonLongPressDuration()) {
    quickActionsLongPowerHandled = true;
    handleShortcutAction(FluiDezSettings::SHORT_PWRBTN::QUICK_ACTIONS);
    return;
  }

  if (quickActionsPopup.handleInput(mappedInput, [this] { requestUpdate(); })) return;

  if (const auto& update = NewsBackgroundUpdate::instance(); update.generation() != newsGeneration) {
    if (update.status() == NewsBackgroundUpdate::Status::Ready) {
      // The new edition may have replaced one of the books on this screen.
      initialBookPath = getCurrentBookPath();
      auto home = makeUniqueNoThrow<HomeActivity>(renderer, mappedInput, HomeMenuItem::NONE, HalDisplay::FAST_REFRESH,
                                                  initialBookPath);
      if (home) {
        activityManager.replaceActivity(std::move(home));
        return;
      }
      LOG_ERR("HOME", "Cannot rebuild Home after a News update");
    }
    RenderLock lock;
    loadNewsStatus();
    lock.unlock();
    requestUpdate();
  }

  const int previousHighlightedBookIdx = getHighlightedBookIndex();
  const int visibleBookCount = getVisibleRecentBookCount();

  if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
    backPressSeen = true;
  }

  // Back opens the most recent book. Requiring a press observed on Home ignores
  // the stale release that can arrive after Back closed the previous activity.
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) && backPressSeen && !recentBooks.empty()) {
    onContinueReading();
    return;
  }

  auto activateHomeMenuAction = [this](const HomeMenuAction action) {
    switch (action) {
      case HomeMenuAction::BrowseFiles:
        onFileBrowserOpen();
        break;
      case HomeMenuAction::Library:
        onLibraryOpen();
        break;
      case HomeMenuAction::OpdsBrowser:
        onOpdsBrowserOpen();
        break;
      case HomeMenuAction::News:
        onNewsOpen();
        break;
      case HomeMenuAction::ReadingStats:
        onReadingStatsOpen();
        break;
      case HomeMenuAction::Bookmarks:
        onSavedItemsOpen();
        break;
      case HomeMenuAction::FileTransfer:
        onFileTransferOpen();
        break;
      case HomeMenuAction::Settings:
        onSettingsOpen();
        break;
    }
  };

  const auto menuItems = buildHomeMenuItems(hasOpdsServers, hasNewsFeeds, hasReadingStats, hasBookmarks, hasClippings);
  auto activateSelectedHomeItem = [this, visibleBookCount, &menuItems, &activateHomeMenuAction]() {
    if (selectorIndex < visibleBookCount) {
      onSelectBook(recentBooks[selectorIndex].path);
      return;
    }
    const int menuIndex = selectorIndex - visibleBookCount;
    if (menuIndex < menuItems.size()) activateHomeMenuAction(menuItems[menuIndex].action);
  };

  if (handleHomeBookActionsLongPress(visibleBookCount)) {
    return;
  }

  // A tap opens its target directly. Moving the highlight on touch-down first
  // cost a whole panel refresh, and the tapped screen had to wait for it.
  auto handleTap = [&] {
    int tapX = 0;
    int tapY = 0;
    int buttonId = -1;
    if (FluiDezTheme::hasNewsRow() && mappedInput.wasScreenTapped(tapX, tapY) &&
        TouchRegistry::getInstance().hitTest(tapX, tapY, TouchRegistry::Button, buttonId) &&
        buttonId == FluiDezTheme::kNewsTouchId) {
      onNewsRowTapped();
      return true;
    }

    int touchedIndex = -1;
    if (mappedInput.wasCoverTapped(touchedIndex)) {
      if (touchedIndex < 0 || touchedIndex >= visibleBookCount) return false;
      selectorIndex = touchedIndex;
      activateSelectedHomeItem();
      return true;
    }
    if (mappedInput.wasItemTapped(touchedIndex)) {
      if (touchedIndex < 0 || touchedIndex >= menuItems.size()) return false;
      selectorIndex = visibleBookCount + touchedIndex;
      activateSelectedHomeItem();
      return true;
    }
    return false;
  };

  if (handleTap()) {
    return;
  }

  const int menuCount = getMenuItemCount();
  buttonNavigator.onNext([this, menuCount] {
    selectorIndex = ButtonNavigator::nextIndex(selectorIndex, menuCount);
    requestUpdate();
  });
  buttonNavigator.onPrevious([this, menuCount] {
    selectorIndex = ButtonNavigator::previousIndex(selectorIndex, menuCount);
    requestUpdate();
  });

  if (getHighlightedBookIndex() != previousHighlightedBookIdx) {
    updateHighlightedBookContext();
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    activateSelectedHomeItem();
  }
}

bool HomeActivity::handleShortcutAction(const FluiDezSettings::SHORT_PWRBTN action) {
  if (action == FluiDezSettings::SHORT_PWRBTN::FILE_BROWSER) {
    onFileBrowserOpen();
    return true;
  }

  if (action != FluiDezSettings::SHORT_PWRBTN::QUICK_ACTIONS) {
    return false;
  }

  if (quickActionsLongPowerHandled && mappedInput.wasReleased(MappedInputManager::Button::Power)) {
    quickActionsLongPowerHandled = false;
    return true;
  }

  QuickActions::showConfiguredPopup(
      quickActionsPopup, [this] { requestUpdate(); },
      [this](const auto selectedAction) {
        if (selectedAction == FluiDezSettings::SHORT_PWRBTN::FORCE_REFRESH) {
          // OptionPopup has already dismissed itself. Repaint Home before flushing
          // so the full refresh cannot preserve the popup in the panel image.
          initialRefreshMode = HalDisplay::FULL_REFRESH;
          requestUpdate();
          return;
        }
        dispatchShortcutAction(selectedAction);
      },
      [](const auto selectedAction) {
        return isPowerButtonActionAvailableOutsideReader(selectedAction) ||
               selectedAction == FluiDezSettings::SHORT_PWRBTN::FILE_BROWSER;
      });
  return true;
}

void HomeActivity::render(RenderLock&&) {
  if (quickActionsPopup.processRender(renderer, mappedInput)) {
    return;
  }

  invalidatePolarityMismatchedCaches();

  const auto& metrics = UITheme::getInstance().getMetrics();
  const auto pageWidth = renderer.getScreenWidth();
  const auto pageHeight = renderer.getScreenHeight();
  const auto displayHomeBuffer = [this] {
    renderer.displayBuffer(initialRefreshMode);
    initialRefreshMode = HalDisplay::FAST_REFRESH;
  };

  renderer.clearScreen();
  bool bufferRestored = coverBufferStored && restoreCoverBuffer();

  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, pageWidth, metrics.homeTopPadding}, nullptr);

  // Record the tile rect so storeCoverBuffer (called from the theme) knows
  // which sub-region of the framebuffer to snapshot. ~16 KB in Portrait
  // instead of the 48 KB full framebuffer the previous bind captured.
  coverRectX = 0;
  coverRectY = metrics.homeTopPadding;
  coverRectW = pageWidth;
  coverRectH = metrics.homeCoverTileHeight;

  GUI.drawRecentBookCover(renderer, Rect{0, metrics.homeTopPadding, pageWidth, metrics.homeCoverTileHeight},
                          recentBooks, selectorIndex, coverRendered, coverBufferStored, bufferRestored,
                          std::bind(&HomeActivity::storeCoverBuffer, this), &globalStats);

  const int menuStartY = metrics.homeTopPadding + metrics.homeCoverTileHeight + metrics.homeMenuTopOffset;
  const int menuEndY = pageHeight - metrics.buttonHintsHeight;
  const int menuHeight = std::max(0, menuEndY - menuStartY);

  const auto menuItems = buildHomeMenuItems(hasOpdsServers, hasNewsFeeds, hasReadingStats, hasBookmarks, hasClippings);
  GUI.drawButtonMenu(
      renderer, Rect{0, menuStartY, pageWidth, menuHeight}, menuItems.size(),
      selectorIndex - getVisibleRecentBookCount(), [&menuItems](int index) { return menuItems[index].label; },
      [&menuItems](int index) { return menuItems[index].icon; });

  const char* readLabel = recentBooks.empty() ? "" : tr(STR_READ);
  const auto labels = mappedInput.mapLabels(readLabel, tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);

  displayHomeBuffer();

  // The panel already shows Home, so missing-thumbnail work can start now.
  // loadRecentCovers() requests its own repaint only when artwork changes;
  // repainting the identical first frame cost a full panel refresh.
  if (!recentsLoaded && !recentsLoading) {
    recentsLoading = true;
    loadRecentCovers(metrics.homeCoverHeight);
  }
}

void HomeActivity::onSelectBook(const std::string& path) { activityManager.goToReader(path); }

void HomeActivity::onFileBrowserOpen() { activityManager.goToFileBrowser(); }

void HomeActivity::onContinueReading() {
  if (!recentBooks.empty()) onSelectBook(recentBooks.front().path);
}

void HomeActivity::onLibraryOpen() { activityManager.goToLibrary(); }

void HomeActivity::onSettingsOpen() { activityManager.goToSettings(); }

void HomeActivity::onFileTransferOpen() { activityManager.goToFileTransfer(); }

void HomeActivity::onOpdsBrowserOpen() { activityManager.goToBrowser(); }

void HomeActivity::onNewsRowTapped() {
  // Today's edition opens straight away; otherwise offer to open or update.
  ReadingStatsDateTime now;
  const uint32_t editionDay = news::editionDay(latestNewsEdition);
  if (editionDay != 0 && halClock.isAvailable() && SETTINGS.clockDateHasBeenSynced &&
      getCurrentLocalReadingStatsDateTime(now) &&
      editionDay == static_cast<uint32_t>(now.date.year) * 10000u + now.date.month * 100u + now.date.day) {
    onSelectBook(latestNewsEdition);
    return;
  }
  onNewsOpen();
}

void HomeActivity::onNewsOpen() {
  // When an edition is already on the card, let the reader open it instead of
  // always downloading again.
  std::string latest = NewsStore::latestEditionPath();
  const bool updating = NewsBackgroundUpdate::instance().running();
  if (latest.empty() && !updating) {
    updateNews();
    return;
  }

  std::vector<std::string> options;
  options.reserve(2);
  if (!latest.empty()) {
    char date[16] = "";
    if (const unsigned day = news::editionDay(latest); day != 0) {
      snprintf(date, sizeof(date), "%02u/%02u/%04u", day % 100, day / 100 % 100, day / 10000);
    }
    char openLabel[96];
    snprintf(openLabel, sizeof(openLabel), tr(STR_NEWS_OPEN_EDITION), date);
    options.emplace_back(openLabel);
  }
  options.emplace_back(updating ? tr(STR_NEWS_CANCEL_UPDATE) : tr(STR_NEWS_UPDATE_NOW));

  startActivityForResult(std::make_unique<OptionSelectionActivity>(renderer, mappedInput, "NewsOpen", StrId::STR_NEWS,
                                                                   std::move(options), 0, false, true, false),
                         [this, updating, latest = std::move(latest)](const ActivityResult& result) {
                           if (result.isCancelled) {
                             requestUpdate();
                             return;
                           }
                           const auto* selection = std::get_if<OptionSelectionResult>(&result.data);
                           if (selection != nullptr && selection->index == 0 && !latest.empty()) {
                             onSelectBook(latest);
                           } else if (updating) {
                             NewsBackgroundUpdate::instance().cancel();
                           } else {
                             updateNews();
                           }
                         });
}

void HomeActivity::updateNews() {
  // Without a background update this restarts into the update screen.
  if (!NewsBackgroundUpdate::instance().start()) {
    activityManager.goToNews();
    return;
  }
  {
    RenderLock lock;
    loadNewsStatus();
  }
  requestUpdate();
}

void HomeActivity::onReadingStatsOpen() {
  if (!SETTINGS.shouldTrackReadingStats()) return;
  const int highlightedBookIdx = getHighlightedBookIndex();
  std::string bookTitle =
      highlightedBookIdx >= 0 ? recentBooks[highlightedBookIdx].title : std::string(tr(STR_READING_STATS));
  const bool hasBookStats =
      highlightedBookIdx >= 0 && (FsHelpers::hasEpubExtension(recentBooks[highlightedBookIdx].path) ||
                                  FsHelpers::hasXtcExtension(recentBooks[highlightedBookIdx].path));
  std::string cachePath = hasBookStats ? getRecentBookCachePath(recentBooks[highlightedBookIdx]) : std::string{};
  const bool showBookStats = !cachePath.empty() && BookStatsTracking::isBookEnabled(cachePath);
  if (!showBookStats) {
    cachePath.clear();
    bookTitle = tr(STR_READING_STATS);
  }
  const BookReadingStats displayBookStats = showBookStats ? currentBookStats : BookReadingStats{};
  const float progress = showBookStats ? currentBookProgressPercent : -1.0f;
  if (showAllDevicesStats) {
    startActivityForResult(
        std::make_unique<BookStatsActivity>(renderer, mappedInput, bookTitle, cachePath, displayBookStats, progress,
                                            false, 0, globalStats, allDevicesGlobalStats, true),
        [this](const ActivityResult& result) {
          mappedInput.suppressNextConfirmRelease();
          const auto* statsResult = std::get_if<ReadingStatsResult>(&result.data);
          if (statsResult && statsResult->changed) {
            globalStats = GlobalReadingStats::load();
            showAllDevicesStats = GlobalReadingStats::hasSyncedStats();
            allDevicesGlobalStats = showAllDevicesStats ? GlobalReadingStats::loadAggregated(globalStats) : globalStats;
            updateHighlightedBookContext();
          }
          requestUpdate();
        });
  } else {
    startActivityForResult(std::make_unique<BookStatsActivity>(renderer, mappedInput, bookTitle, cachePath,
                                                               displayBookStats, progress, false, 0, globalStats, true),
                           [this](const ActivityResult& result) {
                             mappedInput.suppressNextConfirmRelease();
                             const auto* statsResult = std::get_if<ReadingStatsResult>(&result.data);
                             if (statsResult && statsResult->changed) {
                               globalStats = GlobalReadingStats::load();
                               showAllDevicesStats = GlobalReadingStats::hasSyncedStats();
                               allDevicesGlobalStats =
                                   showAllDevicesStats ? GlobalReadingStats::loadAggregated(globalStats) : globalStats;
                               updateHighlightedBookContext();
                             }
                             requestUpdate();
                           });
  }
}

void HomeActivity::onSavedItemsOpen() {
  auto savedItems = makeUniqueNoThrow<SavedItemsHomeActivity>(renderer, mappedInput);
  if (!savedItems) {
    LOG_ERR("HOME", "OOM: saved items activity (%u bytes)", static_cast<unsigned>(sizeof(SavedItemsHomeActivity)));
    requestUpdate();
    return;
  }
  startActivityForResult(std::move(savedItems), [this](const ActivityResult&) { requestUpdate(); });
}
