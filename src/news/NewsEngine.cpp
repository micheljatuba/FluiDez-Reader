#include "NewsEngine.h"

#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <NewsArticleBuilder.h>
#include <NewsEpubWriter.h>
#include <NewsFeedParser.h>
#include <NewsHistory.h>
#include <NewsPageText.h>
#include <NewsText.h>

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <numeric>
#include <utility>

#include "RecentBooksStore.h"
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
// A source that does not answer should not hold up the others for a minute.
constexpr uint32_t SERVER_TIMEOUT_MS = 20000;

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

void loadHistory(news::StoryHistory& history) {
  HalFile file;
  if (!Storage.openFileForRead("NEWS", HISTORY_PATH, file)) return;
  const size_t size = file.fileSize();
  if (size == 0 || size > 16 + news::StoryHistory::MAX_ENTRIES * 4) return;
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

// Keeps the newest editions in /Notícias and only the current one on the
// shelf: earlier editions stay in the folder but leave the recent books.
void pruneOldEditions(const size_t keep, const std::string& current) {
  const auto editions = NewsStore::editionPaths();
  const size_t excess = editions.size() > keep ? editions.size() - keep : 0;
  for (size_t i = 0; i < editions.size(); ++i) {
    if (editions[i] == current) continue;
    RECENT_BOOKS.removeByPath(editions[i]);
    if (i >= excess) continue;
    LOG_INF("NEWS", "Removing old edition %s", editions[i].c_str());
    clearBookCache(editions[i]);
    Storage.remove(editions[i].c_str());
  }
}

uint32_t dayNumber(const ReadingStatsDate& date) {
  return static_cast<uint32_t>(date.year) * 10000 + date.month * 100 + date.day;
}

// Replaces each story's feed text with the text of its web page when the page
// has more of it.
void fetchFullText(news::NewsSection& section, const std::vector<std::string>& links,
                   const news::ArticleOptions& options, const NewsEngine::Callbacks& callbacks,
                   NewsEngine::Progress& progress) {
  progress.storyCount = section.articles.size();
  for (size_t i = 0; i < section.articles.size() && i < links.size(); ++i) {
    if (links[i].empty()) continue;
    if (callbacks.shouldCancel()) break;
    progress.story = i + 1;
    if (callbacks.onProgress) callbacks.onProgress(progress);

    news::ArticlePageExtractor extractor(options.targetChars);
    HttpDownloader::DownloadOptions download;
    download.transport = HttpDownloader::Transport::WOLFSSL;
    // Story pages are hundreds of KB; keep one TLS record buffer for the
    // whole page instead of one allocation per record.
    download.reserveFullRecord = true;
    download.shouldCancel = callbacks.shouldCancel;
    download.timeoutMs = SERVER_TIMEOUT_MS;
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
  progress.story = 0;
  progress.storyCount = 0;
}

}  // namespace

NewsEngine::Job NewsEngine::prepare() {
  Job job;
  job.feeds = NEWS_STORE.getFeeds();
  job.keywords = NEWS_STORE.getKeywords();
  job.articlesPerFeed = NEWS_STORE.getArticlesPerFeed();
  job.summaryChars = NEWS_STORE.getSummaryChars();
  job.keepEditions = NEWS_STORE.getKeepEditions();
  job.onlyNew = NEWS_STORE.getOnlyNew();
  NEWS_STORE.release();
  return job;
}

NewsEngine::Result NewsEngine::build(const Job& job, const Callbacks& callbacks) {
  Result result;
  const ReadingStatsDateTime& now = job.now;
  if (!Storage.ensureDirectoryExists(NEWS_DIR)) {
    LOG_ERR("NEWS", "Cannot create %s", NEWS_DIR);
    return result;
  }

  HalFile file;
  if (!Storage.openFileForWrite("NEWS", TEMP_EDITION, file)) {
    LOG_ERR("NEWS", "Cannot open %s", TEMP_EDITION);
    return result;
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
  info.nextStoryLabel = tr(STR_NEWS_NEXT_STORY);
  news::NewsEpubBuilder builder(zip, std::move(info));
  bool writeOk = builder.begin();

  const auto& feeds = job.feeds;
  const auto globalKeywords = news::parseKeywords(job.keywords);
  std::vector<uint32_t> seenLinks;
  // Every edition is recorded, so turning "only new stories" on later works
  // from the next edition.
  news::StoryHistory history;
  loadHistory(history);
  // One edition per day: an update later the same day rebuilds it with all of
  // today's stories, leaving out only those that earlier days had.
  history.startDay(dayNumber(now.date));
  size_t skippedOld = 0;
  size_t failedSources = 0;

  Progress progress;
  progress.sourceCount = feeds.size();
  for (size_t i = 0; i < feeds.size() && writeOk && !callbacks.shouldCancel(); ++i) {
    const auto& feed = feeds[i];
    const std::string fallbackName = feed.name.empty() ? news::urlHost(feed.url) : feed.name;
    progress.source = i + 1;
    progress.sourceName = fallbackName;
    if (callbacks.onProgress) callbacks.onProgress(progress);

    news::ArticleOptions articleOptions;
    articleOptions.foldedKeywords = feed.keywords.empty() ? globalKeywords : news::parseKeywords(feed.keywords);
    articleOptions.targetChars = job.summaryChars;
    articleOptions.maxChars = job.summaryChars + job.summaryChars / 2;
    news::NewsSection section;
    std::vector<std::string> links;  // Story page of each article in section.

    news::NewsFeedParser parser([&](news::NewsItem& item) {
      uint32_t hash = 0;
      if (!item.link.empty()) {
        hash = news::StoredZipWriter::crc32(item.link);
        if (std::find(seenLinks.begin(), seenLinks.end(), hash) != seenLinks.end()) return true;
        seenLinks.push_back(hash);
        if (job.onlyNew && history.seenBefore(hash)) {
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
      if (!item.link.empty()) result.links.push_back(hash);
      links.push_back(feed.fullText ? std::move(item.link) : std::string());
      return section.articles.size() < job.articlesPerFeed;
    });

    HttpDownloader::DownloadOptions options;
    options.transport = HttpDownloader::Transport::WOLFSSL;
    options.shouldCancel = callbacks.shouldCancel;
    options.timeoutMs = SERVER_TIMEOUT_MS;
    HttpRequestDiagnostics diagnostics;
    const std::string url = UrlUtils::ensureProtocol(feed.url);
    LOG_INF("NEWS", "Fetching %s", UrlUtils::forLog(url).c_str());
    const auto download = HttpDownloader::streamUrl(
        url, [&parser](const uint8_t* data, const size_t length) { return parser.write(data, length); }, nullptr, "",
        "", std::move(options), &diagnostics);

    // Returning false from the data callback (enough stories, or a parse
    // error) ends the transfer early, which the downloader reports as a
    // write failure.
    const bool endedByParser = (download == HttpDownloader::FILE_ERROR || download == HttpDownloader::ABORTED) &&
                               (parser.stopped() || parser.failed());
    const bool downloaded = download == HttpDownloader::OK || endedByParser;
    if (downloaded && !parser.stopped() && !parser.failed()) parser.finish();
    const bool parsed = downloaded && parser.recognized() && (!parser.failed() || !section.articles.empty());
    if (!parsed) {
      LOG_ERR("NEWS", "Feed failed: %s (download %d, recognized %d)", UrlUtils::forLog(url).c_str(),
              static_cast<int>(download), parser.recognized() ? 1 : 0);
      builder.addUnavailable(fallbackName);
      ++failedSources;
      continue;
    }

    section.title = feed.name.empty() && !parser.channelTitle().empty()
                        ? joinParagraphs(news::htmlToParagraphs(parser.channelTitle()), " ")
                        : fallbackName;
    LOG_INF("NEWS", "%s: %u articles", section.title.c_str(), static_cast<unsigned>(section.articles.size()));
    if (feed.fullText) fetchFullText(section, links, articleOptions, callbacks, progress);
    writeOk = builder.addSection(section);
  }

  const bool cancelled = callbacks.shouldCancel();
  if (!cancelled) {
    progress.building = true;
    if (callbacks.onProgress) callbacks.onProgress(progress);
  }

  const size_t articles = builder.articleCount();
  result.noSourceAnswered = failedSources == feeds.size();
  // finish() also closes the ZIP.
  if (!cancelled && writeOk && articles > 0) writeOk = builder.finish() && sink.flush();
  file.close();

  if (cancelled || !writeOk || articles == 0) {
    Storage.remove(TEMP_EDITION);
    if (cancelled) {
      LOG_INF("NEWS", "Update cancelled");
      result.outcome = Outcome::Cancelled;
    } else if (!writeOk) {
      LOG_ERR("NEWS", "Writing the edition failed");
    } else {
      result.outcome = skippedOld > 0 ? Outcome::NothingNew : Outcome::NoArticles;
    }
    return result;
  }

  LOG_INF("NEWS", "Edition built: %u articles, %u already read left out", static_cast<unsigned>(articles),
          static_cast<unsigned>(skippedOld));
  result.outcome = Outcome::Ready;
  return result;
}

std::string NewsEngine::publish(const Job& job, const Result& result) {
  if (result.outcome != Outcome::Ready) return {};
  // One book per day: today's update replaces today's edition, which keeps a
  // single shelf entry and the same place in the folder.
  char editionName[32];
  snprintf(editionName, sizeof(editionName), "%04u-%02u-%02u", job.now.date.year, job.now.date.month, job.now.date.day);
  const std::string path = std::string(NEWS_DIR) + "/" + EDITION_PREFIX + editionName + EDITION_SUFFIX;
  if (Storage.exists(path.c_str())) {
    clearBookCache(path);
    Storage.remove(path.c_str());
  }
  if (!Storage.rename(TEMP_EDITION, path.c_str())) {
    LOG_ERR("NEWS", "Cannot rename the edition to %s", path.c_str());
    Storage.remove(TEMP_EDITION);
    return {};
  }

  news::StoryHistory history;
  loadHistory(history);
  history.startDay(dayNumber(job.now.date));
  history.addToday(result.links);
  saveHistory(history);
  pruneOldEditions(job.keepEditions, path);
  LOG_INF("NEWS", "Edition saved: %s", path.c_str());
  return path;
}

void NewsEngine::discard() { Storage.remove(TEMP_EDITION); }
