#include "NewsUpdateActivity.h"

#include <GfxRenderer.h>
#include <HalClock.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <NewsArticleBuilder.h>
#include <NewsEpubWriter.h>
#include <NewsFeedParser.h>
#include <NewsHistory.h>
#include <NewsPageText.h>
#include <NewsText.h>
#include <WiFi.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

#include "FluiDezSettings.h"
#include "FluiDezState.h"
#include "MappedInputManager.h"
#include "NewsStore.h"
#include "RecentBooksStore.h"
#include "SdCardFontSystem.h"
#include "SilentRestart.h"
#include "activities/ActivityManager.h"
#include "activities/network/WifiSelectionActivity.h"
#include "activities/reader/ReadingStatsUtils.h"
#include "components/TouchHeaderBackButton.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "network/HttpDownloader.h"
#include "util/BookCacheUtils.h"
#include "util/UrlUtils.h"

namespace {

constexpr const char* NEWS_DIR = NewsStore::EDITIONS_DIR;
constexpr char EDITION_PREFIX[] = "Notícias ";
constexpr char EDITION_SUFFIX[] = ".epub";
constexpr char TEMP_EDITION[] = "/Notícias/.edição.tmp";
constexpr char HISTORY_PATH[] = "/.crosspoint/news-history.bin";
constexpr size_t WRITE_BUFFER_SIZE = 4096;

// Buffers the small ZIP header writes into SD-card sized chunks.
class BufferedFileSink {
 public:
  explicit BufferedFileSink(HalFile& file) : file_(file) { buffer_.reserve(WRITE_BUFFER_SIZE); }

  bool write(const uint8_t* data, const size_t length) {
    if (!ok_) return false;
    if (buffer_.size() + length > WRITE_BUFFER_SIZE && !flush()) return false;
    if (length >= WRITE_BUFFER_SIZE) {
      ok_ = file_.write(data, length) == length;
      return ok_;
    }
    buffer_.append(reinterpret_cast<const char*>(data), length);
    return true;
  }

  bool flush() {
    if (!ok_) return false;
    if (!buffer_.empty()) {
      const size_t written = file_.write(buffer_.data(), buffer_.size());
      ok_ = written == buffer_.size();
      if (!ok_)
        LOG_ERR("NEWS", "SD write failed: %u of %u bytes", static_cast<unsigned>(written),
                static_cast<unsigned>(buffer_.size()));
      buffer_.clear();
    }
    return ok_;
  }

 private:
  HalFile& file_;
  std::string buffer_;
  bool ok_ = true;
};

std::string joinParagraphs(const std::vector<std::string>& paragraphs, const char* separator) {
  std::string out;
  for (const auto& paragraph : paragraphs) {
    if (!out.empty()) out += separator;
    out += paragraph;
  }
  return out;
}

const char* editionLanguage() {
  switch (I18n::getInstance().getLanguage()) {
    case Language::PT:
      return "pt-BR";
    case Language::PT2:
      return "pt-PT";
    default:
      return "en";
  }
}

bool currentDateTime(ReadingStatsDateTime& out) {
  if (getCurrentLocalReadingStatsDateTime(out) && out.date.year >= 2025) return true;
  // The clock was never set on this device; the network is up, so ask NTP.
  if (halClock.syncFromNTP()) {
    SETTINGS.clockHasBeenSynced = 1;
    SETTINGS.clockDateHasBeenSynced = 1;
    SETTINGS.saveToFile();
  }
  return getCurrentLocalReadingStatsDateTime(out) && out.date.year >= 2025;
}

bool isEditionName(const char* name) {
  const size_t length = strlen(name);
  const size_t prefix = sizeof(EDITION_PREFIX) - 1;
  const size_t suffix = sizeof(EDITION_SUFFIX) - 1;
  return length > prefix + suffix && strncmp(name, EDITION_PREFIX, prefix) == 0 &&
         strcmp(name + length - suffix, EDITION_SUFFIX) == 0;
}

void loadHistory(news::StoryHistory& history) {
  HalFile file;
  if (!Storage.openFileForRead("NEWS", HISTORY_PATH, file)) return;
  const size_t size = file.fileSize();
  if (size == 0 || size > 8 + news::StoryHistory::MAX_ENTRIES * 4) return;
  std::string bytes(size, '\0');
  if (file.read(reinterpret_cast<uint8_t*>(&bytes[0]), size) == static_cast<int>(size)) history.load(bytes);
}

void saveHistory(const news::StoryHistory& history) {
  const std::string bytes = history.serialize();
  HalFile file;
  if (!Storage.openFileForWrite("NEWS", HISTORY_PATH, file) || file.write(bytes.data(), bytes.size()) != bytes.size()) {
    LOG_ERR("NEWS", "Cannot save the story history");
  }
}

size_t textLength(const std::vector<std::string>& paragraphs) {
  return std::accumulate(paragraphs.begin(), paragraphs.end(), size_t{0},
                         [](const size_t total, const std::string& paragraph) { return total + paragraph.size(); });
}

// Newest edition in /Notícias; names carry the date, so the largest is newest.
std::string latestEditionPath() {
  std::string latest;
  HalFile dir = Storage.open(NEWS_DIR);
  if (!dir || !dir.isDirectory()) return latest;
  char name[128];
  for (auto file = dir.openNextFile(); file; file = dir.openNextFile()) {
    if (file.isDirectory()) continue;
    file.getName(name, sizeof(name));
    if (isEditionName(name) && latest < name) latest = name;
  }
  return latest.empty() ? latest : std::string(NEWS_DIR) + "/" + latest;
}

// Keeps the newest editions. Names carry the date and time, so name order is
// chronological order.
void pruneOldEditions(const size_t keep, const std::string& current) {
  std::vector<std::string> editions;
  {
    HalFile dir = Storage.open(NEWS_DIR);
    if (!dir || !dir.isDirectory()) return;
    char name[128];
    for (auto file = dir.openNextFile(); file; file = dir.openNextFile()) {
      if (file.isDirectory()) continue;
      file.getName(name, sizeof(name));
      if (isEditionName(name)) editions.emplace_back(std::string(NEWS_DIR) + "/" + name);
    }
  }
  if (editions.size() <= keep) return;
  std::sort(editions.begin(), editions.end());
  const size_t excess = editions.size() - keep;
  for (size_t i = 0; i < excess; ++i) {
    if (editions[i] == current) continue;
    LOG_INF("NEWS", "Removing old edition %s", editions[i].c_str());
    clearBookCache(editions[i]);
    RECENT_BOOKS.removeByPath(editions[i]);
    Storage.remove(editions[i].c_str());
  }
}

}  // namespace

void NewsUpdateActivity::onEnter() {
  Activity::onEnter();
  sdFontSystem.releaseLoadedFont(renderer);

  if (!NEWS_STORE.hasFeeds()) {
    state = State::NoFeeds;
    requestUpdate();
    return;
  }

#ifdef SIMULATOR
  state = State::Updating;
  requestUpdate();
#else
  if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
    state = State::Updating;
    requestUpdate();
  } else {
    launchWifiSelection();
  }
#endif
}

void NewsUpdateActivity::onExit() {
  Activity::onExit();
  NEWS_STORE.release();

#ifndef SIMULATOR
  if (WiFi.getMode() != WIFI_MODE_NULL) {
    WiFi.disconnect(false);
    delay(30);
  }
  // News runs from the minimal network boot; restart to bring the full app
  // back (openEdition already restarted into the reader when it succeeded).
  if (restartOnExit) silentRestart();
#endif
}

void NewsUpdateActivity::launchWifiSelection() {
  state = State::WifiSelection;
  startActivityForResult(std::make_unique<WifiSelectionActivity>(renderer, mappedInput),
                         [this](const ActivityResult& result) {
                           if (result.isCancelled) {
                             finish();
                             return;
                           }
                           state = State::Updating;
                           requestUpdate();
                         });
}

void NewsUpdateActivity::setProgress(const size_t index, const size_t count, const std::string& source) {
  sourceIndex = index;
  sourceCount = count;
  sourceName = source;
  storyIndex = 0;
  storyCount = 0;
  requestUpdateAndWait();
}

void NewsUpdateActivity::setStoryProgress(const size_t index, const size_t count) {
  storyIndex = index;
  storyCount = count;
  requestUpdateAndWait();
}

void NewsUpdateActivity::fetchFullText(news::NewsSection& section, const std::vector<std::string>& links,
                                       const news::ArticleOptions& options) {
  for (size_t i = 0; i < section.articles.size() && i < links.size(); ++i) {
    if (links[i].empty()) continue;
    setStoryProgress(i + 1, section.articles.size());

    news::ArticlePageExtractor extractor(options.targetChars);
    HttpDownloader::DownloadOptions download;
    download.transport = HttpDownloader::Transport::WOLFSSL;
    // Story pages are hundreds of KB; keep one TLS record buffer for the
    // whole page instead of one allocation per record.
    download.reserveFullRecord = true;
    const std::string url = UrlUtils::ensureProtocol(links[i]);
    const auto result = HttpDownloader::streamUrl(
        url, [&extractor](const uint8_t* data, const size_t length) { return extractor.write(data, length); }, nullptr,
        "", "", std::move(download));
    // FILE_ERROR here means the extractor had enough text and stopped reading.
    if (result != HttpDownloader::OK && result != HttpDownloader::FILE_ERROR) {
      LOG_INF("NEWS", "Story page unavailable (%d): %s", static_cast<int>(result), UrlUtils::forLog(url).c_str());
      continue;
    }

    auto& article = section.articles[i];
    auto paragraphs = extractor.takeParagraphs();
    if (!paragraphs.empty() && news::foldForMatch(paragraphs.front()) == news::foldForMatch(article.title)) {
      paragraphs.erase(paragraphs.begin());
    }
    const size_t pageChars = textLength(paragraphs);
    if (pageChars > textLength(article.paragraphs)) {
      article.paragraphs = news::summarize(paragraphs, options.targetChars, options.maxChars);
    }
    LOG_INF("NEWS", "Story page: %u KB read, %u chars", static_cast<unsigned>(extractor.bytesSeen() / 1024),
            static_cast<unsigned>(pageChars));
  }
  storyIndex = 0;
  storyCount = 0;
}

void NewsUpdateActivity::runUpdate() {
  ReadingStatsDateTime now;
  if (!currentDateTime(now)) {
    // Without a date the edition still works; it is just named by build time.
    now = {};
    now.date.year = 2026;
    now.date.month = 1;
    now.date.day = 1;
  }

  if (!Storage.ensureDirectoryExists(NEWS_DIR)) {
    LOG_ERR("NEWS", "Cannot create %s", NEWS_DIR);
    state = State::Failed;
    requestUpdate();
    return;
  }

  HalFile file;
  if (!Storage.openFileForWrite("NEWS", TEMP_EDITION, file)) {
    LOG_ERR("NEWS", "Cannot open %s", TEMP_EDITION);
    state = State::Failed;
    requestUpdate();
    return;
  }

  char dateLabel[16];
  snprintf(dateLabel, sizeof(dateLabel), "%02u/%02u/%04u", now.date.day, now.date.month, now.date.year);
  char editionTitle[96];
  snprintf(editionTitle, sizeof(editionTitle), tr(STR_NEWS_EDITION_TITLE), dateLabel);
  char stamp[24];
  snprintf(stamp, sizeof(stamp), "%04u%02u%02u-%02u%02u", now.date.year, now.date.month, now.date.day, now.hour,
           now.minute);

  char modified[24] = "2026-01-01T00:00:00Z";
  const time_t utcNow = time(nullptr);
  struct tm utc{};
  if (gmtime_r(&utcNow, &utc) && utc.tm_year + 1900 >= 2025) {
    strftime(modified, sizeof(modified), "%Y-%m-%dT%H:%M:%SZ", &utc);
  }

  BufferedFileSink sink(file);
  news::StoredZipWriter zip([&sink](const uint8_t* data, const size_t length) { return sink.write(data, length); },
                            news::StoredZipWriter::dosDateFor(now.date.year, now.date.month, now.date.day),
                            static_cast<uint16_t>((now.hour << 11) | (now.minute << 5)));

  news::NewsEpubBuilder::Info info;
  info.title = editionTitle;
  info.identifier = std::string("fluidez-news-") + stamp;
  info.language = editionLanguage();
  char clock[8];
  snprintf(clock, sizeof(clock), "%02u:%02u", now.hour, now.minute);
  char updatedAt[64];
  snprintf(updatedAt, sizeof(updatedAt), tr(STR_NEWS_UPDATED_AT), clock);
  info.dateLabel = updatedAt;
  info.modified = modified;
  info.contentsLabel = tr(STR_NEWS_IN_THIS_EDITION);
  info.unavailableLabel = tr(STR_NEWS_NOT_UPDATED);
  info.backToIndexLabel = tr(STR_NEWS_MORE_FROM_SOURCE);
  info.backToFrontLabel = tr(STR_NEWS_BACK_TO_FRONT);
  info.storyBackLabel = tr(STR_NEWS_BACK_TO_STORIES);
  news::NewsEpubBuilder builder(zip, std::move(info));
  bool writeOk = builder.begin();

  const auto& feeds = NEWS_STORE.getFeeds();
  const size_t perFeed = NEWS_STORE.getArticlesPerFeed();
  const size_t target = NEWS_STORE.getSummaryChars();
  const auto globalKeywords = news::parseKeywords(NEWS_STORE.getKeywords());
  const bool onlyNew = NEWS_STORE.getOnlyNew();
  std::vector<uint32_t> seenLinks;
  // Every edition is recorded, so turning "only new stories" on later works
  // from the next edition.
  news::StoryHistory history;
  loadHistory(history);
  std::vector<uint32_t> editionLinks;
  size_t skippedOld = 0;

  for (size_t i = 0; i < feeds.size() && writeOk; ++i) {
    const auto& feed = feeds[i];
    const std::string fallbackName = feed.name.empty() ? news::urlHost(feed.url) : feed.name;
    setProgress(i + 1, feeds.size(), fallbackName);

    news::ArticleOptions articleOptions;
    articleOptions.foldedKeywords = feed.keywords.empty() ? globalKeywords : news::parseKeywords(feed.keywords);
    articleOptions.targetChars = target;
    articleOptions.maxChars = target + target / 2;
    news::NewsSection section;
    std::vector<std::string> links;  // Story page of each article in section.

    news::NewsFeedParser parser([&](news::NewsItem& item) {
      uint32_t hash = 0;
      if (!item.link.empty()) {
        hash = news::StoredZipWriter::crc32(item.link);
        if (std::find(seenLinks.begin(), seenLinks.end(), hash) != seenLinks.end()) return true;
        seenLinks.push_back(hash);
        if (onlyNew && history.contains(hash)) {
          ++skippedOld;
          return true;
        }
      }

      news::NewsArticle article;
      if (!news::buildArticle(item, articleOptions, article)) return true;
      const std::string host = news::urlHost(item.link.empty() ? feed.url : item.link);
      if (!host.empty()) {
        char source[160];
        snprintf(source, sizeof(source), tr(STR_NEWS_SOURCE), host.c_str());
        article.source = source;
      }
      section.articles.push_back(std::move(article));
      if (!item.link.empty()) editionLinks.push_back(hash);
      links.push_back(feed.fullText ? std::move(item.link) : std::string());
      return section.articles.size() < perFeed;
    });

    HttpDownloader::DownloadOptions options;
    options.transport = HttpDownloader::Transport::WOLFSSL;
    HttpRequestDiagnostics diagnostics;
    const std::string url = UrlUtils::ensureProtocol(feed.url);
    LOG_INF("NEWS", "Fetching %s", UrlUtils::forLog(url).c_str());
    const auto result = HttpDownloader::streamUrl(
        url, [&parser](const uint8_t* data, const size_t length) { return parser.write(data, length); }, nullptr, "",
        "", std::move(options), &diagnostics);

    // Returning false from the data callback (enough stories, or a parse
    // error) ends the transfer early, which the downloader reports as a
    // write failure.
    const bool endedByParser = (result == HttpDownloader::FILE_ERROR || result == HttpDownloader::ABORTED) &&
                               (parser.stopped() || parser.failed());
    const bool downloaded = result == HttpDownloader::OK || endedByParser;
    if (downloaded && !parser.stopped() && !parser.failed()) parser.finish();
    const bool parsed = downloaded && parser.recognized() && (!parser.failed() || !section.articles.empty());
    if (!parsed) {
      LOG_ERR("NEWS", "Feed failed: %s (download %d, recognized %d)", UrlUtils::forLog(url).c_str(),
              static_cast<int>(result), parser.recognized() ? 1 : 0);
      builder.addUnavailable(fallbackName);
      continue;
    }

    section.title = feed.name.empty() && !parser.channelTitle().empty()
                        ? joinParagraphs(news::htmlToParagraphs(parser.channelTitle()), " ")
                        : fallbackName;
    LOG_INF("NEWS", "%s: %u articles", section.title.c_str(), static_cast<unsigned>(section.articles.size()));
    if (feed.fullText) fetchFullText(section, links, articleOptions);
    writeOk = builder.addSection(section);
  }

  building = true;
  requestUpdateAndWait();

  const size_t articles = builder.articleCount();
  // finish() also closes the ZIP.
  if (writeOk && articles > 0) writeOk = builder.finish() && sink.flush();
  file.close();

  if (!writeOk || articles == 0) {
    if (!writeOk) LOG_ERR("NEWS", "Writing the edition failed");
    Storage.remove(TEMP_EDITION);
    building = false;
    if (!writeOk) {
      state = State::Failed;
    } else {
      state = skippedOld > 0 ? State::NothingNew : State::NoArticles;
    }
    requestUpdate();
    return;
  }

  char editionName[64];
  snprintf(editionName, sizeof(editionName), "%04u-%02u-%02u %02uh%02u", now.date.year, now.date.month, now.date.day,
           now.hour, now.minute);
  std::string path = std::string(NEWS_DIR) + "/" + EDITION_PREFIX + editionName + EDITION_SUFFIX;
  if (Storage.exists(path.c_str())) {
    // A second update in the same minute keeps the first edition: with "only
    // new stories" it holds stories this one leaves out. The seconds keep the
    // names in chronological order.
    snprintf(editionName, sizeof(editionName), "%04u-%02u-%02u %02uh%02um%02u", now.date.year, now.date.month,
             now.date.day, now.hour, now.minute, now.second);
    path = std::string(NEWS_DIR) + "/" + EDITION_PREFIX + editionName + EDITION_SUFFIX;
    if (Storage.exists(path.c_str())) {
      clearBookCache(path);
      Storage.remove(path.c_str());
    }
  }
  if (!Storage.rename(TEMP_EDITION, path.c_str())) {
    LOG_ERR("NEWS", "Cannot rename the edition to %s", path.c_str());
    Storage.remove(TEMP_EDITION);
    building = false;
    state = State::Failed;
    requestUpdate();
    return;
  }

  LOG_INF("NEWS", "Edition saved: %s (%u articles, %u already read left out)", path.c_str(),
          static_cast<unsigned>(articles), static_cast<unsigned>(skippedOld));
  history.add(editionLinks);
  saveHistory(history);
  pruneOldEditions(NEWS_STORE.getKeepEditions(), path);
  openEdition(path);
}

void NewsUpdateActivity::openEdition(const std::string& path) {
  APP_STATE.openEpubPath = path;
  APP_STATE.saveToFile();
#ifdef SIMULATOR
  activityManager.goToReader(path);
#else
  restartOnExit = false;
  if (WiFi.getMode() != WIFI_MODE_NULL) {
    WiFi.disconnect(false);
    delay(30);
  }
  silentRestartToReader();
#endif
}

void NewsUpdateActivity::openLatestEdition() {
  const std::string path = latestEditionPath();
  if (path.empty()) {
    finish();
    return;
  }
  openEdition(path);
}

void NewsUpdateActivity::loop() {
  if (state == State::WifiSelection) return;

  if (state == State::Updating) {
    requestUpdateAndWait();
    runUpdate();
    return;
  }

  if (TouchHeaderBackButton::wasTapped(mappedInput, renderer)) {
    finish();
    return;
  }

  int x = 0;
  int y = 0;
  if (state == State::NothingNew) {
    if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
      finish();
    } else if (mappedInput.wasPressed(MappedInputManager::Button::Confirm) || mappedInput.wasScreenTapped(x, y)) {
      openLatestEdition();
    }
    return;
  }
  if (mappedInput.wasPressed(MappedInputManager::Button::Back) ||
      mappedInput.wasPressed(MappedInputManager::Button::Confirm) || mappedInput.wasScreenTapped(x, y)) {
    finish();
  }
}

void NewsUpdateActivity::render(RenderLock&&) {
  const auto pageHeight = renderer.getScreenHeight();
  renderer.clearScreen();

  const Rect header = TouchHeaderBackButton::headerRect(renderer, mappedInput);
  if (mappedInput.hasTouchHardware()) {
    TouchHeaderBackButton::draw(renderer, header, tr(STR_NEWS), false);
  } else {
    GUI.drawHeader(renderer, header, tr(STR_NEWS));
  }

  const int midY = pageHeight / 2;
  switch (state) {
    case State::WifiSelection:
    case State::Updating:
      if (building) {
        renderer.drawCenteredText(UI_12_FONT_ID, midY, tr(STR_NEWS_BUILDING), true, EpdFontFamily::BOLD);
      } else if (sourceCount == 0) {
        renderer.drawCenteredText(UI_12_FONT_ID, midY, tr(STR_NEWS_UPDATING), true, EpdFontFamily::BOLD);
      } else {
        renderer.drawCenteredText(UI_12_FONT_ID, midY - 30, tr(STR_NEWS_UPDATING), true, EpdFontFamily::BOLD);
        char progress[48];
        snprintf(progress, sizeof(progress), tr(STR_NEWS_FEED_PROGRESS), static_cast<unsigned>(sourceIndex),
                 static_cast<unsigned>(sourceCount));
        renderer.drawCenteredText(UI_10_FONT_ID, midY + 5, progress);
        const std::string name =
            renderer.truncatedText(UI_10_FONT_ID, sourceName.c_str(), renderer.getScreenWidth() - 40);
        renderer.drawCenteredText(UI_10_FONT_ID, midY + 35, name.c_str());
        if (storyCount > 0) {
          char story[64];
          snprintf(story, sizeof(story), tr(STR_NEWS_STORY_PROGRESS), static_cast<unsigned>(storyIndex),
                   static_cast<unsigned>(storyCount));
          renderer.drawCenteredText(UI_10_FONT_ID, midY + 65, story);
        }
      }
      break;
    case State::NoFeeds:
      renderer.drawCenteredText(UI_12_FONT_ID, midY - 20, tr(STR_NEWS_NO_FEEDS), true, EpdFontFamily::BOLD);
      renderer.drawCenteredText(UI_10_FONT_ID, midY + 10, tr(STR_NEWS_NO_FEEDS_HINT));
      break;
    case State::NoArticles:
      renderer.drawCenteredText(UI_12_FONT_ID, midY - 20, tr(STR_NEWS_NO_ARTICLES), true, EpdFontFamily::BOLD);
      renderer.drawCenteredText(UI_10_FONT_ID, midY + 10, tr(STR_NEWS_NO_ARTICLES_HINT));
      break;
    case State::NothingNew:
      renderer.drawCenteredText(UI_12_FONT_ID, midY - 20, tr(STR_NEWS_NOTHING_NEW), true, EpdFontFamily::BOLD);
      renderer.drawCenteredText(UI_10_FONT_ID, midY + 10, tr(STR_NEWS_NOTHING_NEW_HINT));
      break;
    case State::Failed:
      renderer.drawCenteredText(UI_12_FONT_ID, midY - 20, tr(STR_NEWS_SAVE_FAILED), true, EpdFontFamily::BOLD);
      renderer.drawCenteredText(UI_10_FONT_ID, midY + 10, tr(STR_CHECK_SERIAL_OUTPUT));
      break;
  }

  if (state != State::Updating && state != State::WifiSelection) {
    const auto labels = mappedInput.mapLabels(mappedInput.withBackArrow(tr(STR_BACK)),
                                              state == State::NothingNew ? tr(STR_OPEN) : "", "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  }

  renderer.displayBuffer(screenTransitionRefresh.modeFor(static_cast<uint8_t>(state)));
}
