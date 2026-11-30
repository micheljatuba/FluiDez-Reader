#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "activities/Activity.h"
#include "activities/ScreenTransitionRefresh.h"

namespace news {
struct ArticleOptions;
struct NewsSection;
}  // namespace news

// Downloads the RSS/Atom sources configured on the web portal's News page and
// turns them into one EPUB edition in /Notícias, then opens it in the reader.
// Runs from the minimal network boot (like the OPDS browser), so it has the
// whole heap for TLS and restarts into the reader or Home when it is done.
class NewsUpdateActivity final : public Activity {
 public:
  NewsUpdateActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("NewsUpdate", renderer, mappedInput) {}

  void onEnter() override;
  void onExit() override;
  void loop() override;
  bool skipLoopDelay() override { return state == State::Updating; }
  void render(RenderLock&&) override;

 private:
  enum class State : uint8_t { WifiSelection, Updating, NoFeeds, NoArticles, NothingNew, Failed };

  void launchWifiSelection();
  void runUpdate();
  void setProgress(size_t index, size_t count, const std::string& source);
  void setStoryProgress(size_t index, size_t count);
  // Replaces each story's feed text with the text of its web page when the
  // page has more of it.
  void fetchFullText(news::NewsSection& section, const std::vector<std::string>& links,
                     const news::ArticleOptions& options);
  void openEdition(const std::string& path);
  void openLatestEdition();

  State state = State::Updating;
  ScreenTransitionRefresh screenTransitionRefresh;
  std::string sourceName;
  size_t sourceIndex = 0;
  size_t sourceCount = 0;
  size_t storyIndex = 0;  // Full-text page being read, 0 while reading the feed.
  size_t storyCount = 0;
  bool building = false;
  bool restartOnExit = true;
};
