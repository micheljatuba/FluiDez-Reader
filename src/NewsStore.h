#pragma once
#include <ArduinoJson.h>
#include <PersistableStore.h>

#include <cstdint>
#include <string>
#include <vector>

struct NewsFeedConfig {
  std::string name;
  std::string url;
  // Comma-separated topics for this feed; empty uses the global keywords.
  std::string keywords;
  // Download each story's web page for its full text, for feeds that only
  // publish a short preview.
  bool fullText = false;
};

/**
 * News feeds and edition preferences, edited from the web portal's News page
 * and read by NewsUpdateActivity. Stored at /.crosspoint/news.json.
 */
class NewsStore : public PersistableStore<NewsStore> {
 public:
  static constexpr size_t MAX_FEEDS = 16;
  static constexpr uint8_t DEFAULT_ARTICLES_PER_FEED = 8;
  static constexpr uint8_t MAX_ARTICLES_PER_FEED = 30;
  static constexpr uint8_t DEFAULT_KEEP_EDITIONS = 7;
  static constexpr uint8_t MAX_KEEP_EDITIONS = 60;
  // Target and hard limit for each article summary, in bytes of UTF-8 text.
  static constexpr uint16_t DEFAULT_SUMMARY_CHARS = 2400;
  static constexpr uint16_t MIN_SUMMARY_CHARS = 600;
  static constexpr uint16_t MAX_SUMMARY_CHARS = 6000;

  static const char* getFilePath() { return "/.crosspoint/news.json"; }
  // Folder that holds the News editions.
  static constexpr const char* EDITIONS_DIR =
      "/Not\xC3\xAD"
      "cias";
  // True for a book inside EDITIONS_DIR (the reader steps back through its
  // indexes instead of leaving the book).
  static bool isEditionPath(const std::string& path) {
    const std::string prefix = std::string(EDITIONS_DIR) + "/";
    return path.compare(0, prefix.size(), prefix) == 0;
  }
  // True for an edition file name, e.g. "Notícias 2026-11-30.epub".
  static bool isEditionName(const char* name);
  // Every edition in EDITIONS_DIR, oldest first (names carry the date).
  static std::vector<std::string> editionPaths();
  // Newest edition, or empty when there is none.
  static std::string latestEditionPath();
  // An edition's date as yyyymmdd, read from its name; 0 when it has none.
  static uint32_t editionDay(const std::string& path);
  void toJson(JsonDocument& doc) const;
  bool fromJson(JsonVariantConst doc);
  bool loadFromFile();
  void release();

  const std::vector<NewsFeedConfig>& getFeeds() const {
    ensureLoaded();
    return feeds;
  }
  bool hasFeeds() const {
    ensureLoaded();
    return !feeds.empty();
  }
  const std::string& getKeywords() const {
    ensureLoaded();
    return keywords;
  }
  uint8_t getArticlesPerFeed() const {
    ensureLoaded();
    return articlesPerFeed;
  }
  uint8_t getKeepEditions() const {
    ensureLoaded();
    return keepEditions;
  }
  uint16_t getSummaryChars() const {
    ensureLoaded();
    return summaryChars;
  }
  // Leave out stories that an earlier edition already had.
  bool getOnlyNew() const {
    ensureLoaded();
    return onlyNew;
  }

  // Replaces the whole configuration (from the web portal) and saves it.
  // Out-of-range numbers are clamped to the limits above.
  bool replace(std::vector<NewsFeedConfig> newFeeds, std::string newKeywords, int newArticlesPerFeed,
               int newKeepEditions, int newSummaryChars, bool newOnlyNew);

 private:
  NewsStore() = default;
  friend class PersistableStore<NewsStore>;

  std::vector<NewsFeedConfig> feeds;
  std::string keywords;
  uint8_t articlesPerFeed = DEFAULT_ARTICLES_PER_FEED;
  uint8_t keepEditions = DEFAULT_KEEP_EDITIONS;
  uint16_t summaryChars = DEFAULT_SUMMARY_CHARS;
  bool onlyNew = true;
};

#define NEWS_STORE NewsStore::getInstance()
