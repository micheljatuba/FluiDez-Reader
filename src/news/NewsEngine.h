#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "NewsStore.h"
#include "activities/reader/ReadingStatsUtils.h"

// Builds a News edition from the configured feeds. It draws nothing and shares
// no store with the app, so the update screen can run it on the main task and
// NewsBackgroundUpdate on a task of its own while the reader stays usable.
//
// An update has three steps: prepare() and publish() touch app-wide stores and
// belong to the main task; build() does the slow work and may run anywhere.
class NewsEngine {
 public:
  enum class Outcome : uint8_t { Ready, NothingNew, NoArticles, Failed, Cancelled };

  struct Job {
    std::vector<NewsFeedConfig> feeds;
    std::string keywords;
    size_t articlesPerFeed = 0;
    size_t summaryChars = 0;
    size_t keepEditions = 0;
    bool onlyNew = true;
    ReadingStatsDateTime now;
  };

  struct Progress {
    size_t source = 0;  // 1-based; 0 before the first source.
    size_t sourceCount = 0;
    size_t story = 0;  // Full-text page being read, 0 while reading the feed.
    size_t storyCount = 0;
    std::string sourceName;
    bool building = false;
  };

  struct Callbacks {
    // Both are called from the task that runs build(). onProgress may be empty.
    std::function<void(const Progress&)> onProgress;
    // Asked several times a second except while connecting to a server.
    std::function<bool()> shouldCancel;
  };

  struct Result {
    Outcome outcome = Outcome::Failed;
    bool noSourceAnswered = false;  // Tells a network problem from sources without stories.
    std::vector<uint32_t> links;    // Stories in the edition, for the history.
  };

  // Copies the News configuration. The caller fills in Job::now.
  static Job prepare();
  // Downloads the sources and writes the finished edition to a temporary file.
  static Result build(const Job& job, const Callbacks& callbacks);
  // Puts the finished edition in /Notícias, replacing the one from the same
  // day, and drops editions beyond the limit. Returns its path, or empty.
  static std::string publish(const Job& job, const Result& result);
  // Drops a finished edition that will not be published.
  static void discard();
};
