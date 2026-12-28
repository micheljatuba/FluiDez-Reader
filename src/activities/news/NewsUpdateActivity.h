#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "activities/Activity.h"
#include "activities/ScreenTransitionRefresh.h"
#include "news/NewsEngine.h"

// Downloads the RSS/Atom sources configured on the web portal's News page and
// turns them into one EPUB edition in /Notícias, then opens it in the reader.
// Runs from the minimal network boot (like the OPDS browser), so it has the
// whole heap for TLS and restarts into the reader or Home when it is done.
// Boards that can run NewsBackgroundUpdate only come here to pick a network or
// set the clock.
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
  // Called while the update runs. Repaints the latest progress when enough time
  // has passed and the panel is free, and reads the Back button.
  void showProgress();
  bool pollCancel();
  void openEdition(const std::string& path);
  void openLatestEdition();

  State state = State::Updating;
  ScreenTransitionRefresh screenTransitionRefresh;
  NewsEngine::Progress shownProgress;  // Guarded by RenderLock.
  NewsEngine::Progress latestProgress;
  bool progressChanged = false;
  uint32_t lastProgressMs = 0;
  bool cancelled = false;
  bool restartOnExit = true;
};
