#include "NewsStore.h"

#include <HalStorage.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <utility>

namespace {

constexpr char EDITION_PREFIX[] =
    "Not\xC3\xAD"
    "cias ";
constexpr char EDITION_SUFFIX[] = ".epub";

uint8_t clampArticles(const int value) {
  return static_cast<uint8_t>(std::clamp(value, 1, static_cast<int>(NewsStore::MAX_ARTICLES_PER_FEED)));
}

uint8_t clampEditions(const int value) {
  return static_cast<uint8_t>(std::clamp(value, 1, static_cast<int>(NewsStore::MAX_KEEP_EDITIONS)));
}

uint16_t clampSummary(const int value) {
  return static_cast<uint16_t>(std::clamp(value, static_cast<int>(NewsStore::MIN_SUMMARY_CHARS),
                                          static_cast<int>(NewsStore::MAX_SUMMARY_CHARS)));
}

}  // namespace

void NewsStore::toJson(JsonDocument& doc) const {
  JsonArray arr = doc["feeds"].to<JsonArray>();
  for (const auto& feed : feeds) {
    JsonObject obj = arr.add<JsonObject>();
    obj["name"] = feed.name;
    obj["url"] = feed.url;
    if (!feed.keywords.empty()) obj["keywords"] = feed.keywords;
    if (feed.fullText) obj["fullText"] = true;
  }
  doc["keywords"] = keywords;
  doc["articlesPerFeed"] = articlesPerFeed;
  doc["keepEditions"] = keepEditions;
  doc["summaryChars"] = summaryChars;
  doc["onlyNew"] = onlyNew;
}

bool NewsStore::fromJson(JsonVariantConst doc) {
  feeds.clear();
  JsonArrayConst arr = doc["feeds"].as<JsonArrayConst>();
  feeds.reserve(std::min(arr.size(), MAX_FEEDS));
  for (JsonObjectConst obj : arr) {
    if (feeds.size() >= MAX_FEEDS) break;
    NewsFeedConfig feed;
    feed.name = obj["name"] | "";
    feed.url = obj["url"] | "";
    feed.keywords = obj["keywords"] | "";
    feed.fullText = obj["fullText"] | false;
    if (!feed.url.empty()) feeds.push_back(std::move(feed));
  }
  keywords = doc["keywords"] | "";
  articlesPerFeed = clampArticles(doc["articlesPerFeed"] | static_cast<int>(DEFAULT_ARTICLES_PER_FEED));
  keepEditions = clampEditions(doc["keepEditions"] | static_cast<int>(DEFAULT_KEEP_EDITIONS));
  summaryChars = clampSummary(doc["summaryChars"] | static_cast<int>(DEFAULT_SUMMARY_CHARS));
  onlyNew = doc["onlyNew"] | true;
  return true;
}

bool NewsStore::loadFromFile() {
  feeds.clear();
  keywords.clear();
  articlesPerFeed = DEFAULT_ARTICLES_PER_FEED;
  keepEditions = DEFAULT_KEEP_EDITIONS;
  summaryChars = DEFAULT_SUMMARY_CHARS;
  onlyNew = true;
  return PersistableStore<NewsStore>::loadFromFile();
}

void NewsStore::release() {
  std::vector<NewsFeedConfig>().swap(feeds);
  std::string().swap(keywords);
  loadAttempted_ = false;
}

bool NewsStore::replace(std::vector<NewsFeedConfig> newFeeds, std::string newKeywords, const int newArticlesPerFeed,
                        const int newKeepEditions, const int newSummaryChars, const bool newOnlyNew) {
  ensureLoaded();
  if (newFeeds.size() > MAX_FEEDS) newFeeds.resize(MAX_FEEDS);
  newFeeds.erase(
      std::remove_if(newFeeds.begin(), newFeeds.end(), [](const NewsFeedConfig& f) { return f.url.empty(); }),
      newFeeds.end());
  feeds = std::move(newFeeds);
  keywords = std::move(newKeywords);
  articlesPerFeed = clampArticles(newArticlesPerFeed);
  keepEditions = clampEditions(newKeepEditions);
  summaryChars = clampSummary(newSummaryChars);
  onlyNew = newOnlyNew;
  return saveToFile();
}

bool NewsStore::isEditionName(const char* name) {
  const size_t length = strlen(name);
  const size_t prefix = sizeof(EDITION_PREFIX) - 1;
  const size_t suffix = sizeof(EDITION_SUFFIX) - 1;
  return length > prefix + suffix && strncmp(name, EDITION_PREFIX, prefix) == 0 &&
         strcmp(name + length - suffix, EDITION_SUFFIX) == 0;
}

std::vector<std::string> NewsStore::editionPaths() {
  std::vector<std::string> editions;
  HalFile dir = Storage.open(EDITIONS_DIR);
  if (!dir || !dir.isDirectory()) return editions;
  char name[128];
  for (auto file = dir.openNextFile(); file; file = dir.openNextFile()) {
    if (file.isDirectory()) continue;
    file.getName(name, sizeof(name));
    if (isEditionName(name)) editions.emplace_back(std::string(EDITIONS_DIR) + "/" + name);
  }
  std::sort(editions.begin(), editions.end());
  return editions;
}

std::string NewsStore::latestEditionPath() {
  auto editions = editionPaths();
  return editions.empty() ? std::string() : std::move(editions.back());
}

uint32_t NewsStore::editionDay(const std::string& path) {
  // Edition names start with the date: ".../Notícias 2026-11-30.epub".
  const size_t slash = path.rfind('/');
  const size_t space = path.find(' ', slash == std::string::npos ? 0 : slash + 1);
  unsigned year = 0, month = 0, day = 0;
  if (space == std::string::npos || sscanf(path.c_str() + space + 1, "%4u-%2u-%2u", &year, &month, &day) != 3 ||
      month < 1 || month > 12 || day < 1 || day > 31) {
    return 0;
  }
  return year * 10000u + month * 100u + day;
}
