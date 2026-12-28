#include "NewsUpdateActivity.h"

#include <GfxRenderer.h>
#include <HalClock.h>
#include <I18n.h>
#include <Logging.h>
#include <WiFi.h>

#include <cstdio>
#include <string>
#include <utility>

#include "FluiDezSettings.h"
#include "FluiDezState.h"
#include "MappedInputManager.h"
#include "NewsStore.h"
#include "SdCardFontSystem.h"
#include "SilentRestart.h"
#include "activities/ActivityManager.h"
#include "activities/network/WifiSelectionActivity.h"
#include "activities/reader/ReadingStatsUtils.h"
#include "components/TouchHeaderBackButton.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {

// Each repaint takes the panel half a second; downloads go on meanwhile.
constexpr uint32_t PROGRESS_REPAINT_MS = 3000;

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

void NewsUpdateActivity::showProgress() {
  if (!progressChanged || millis() - lastProgressMs < PROGRESS_REPAINT_MS) return;
  // While the previous repaint still runs, keep downloading instead of waiting.
  RenderLock lock(RenderLock::Mode::Try);
  if (!lock.ownsLock()) return;
  shownProgress = latestProgress;
  lock.unlock();
  progressChanged = false;
  lastProgressMs = millis();
  requestUpdate(true);
}

bool NewsUpdateActivity::pollCancel() {
  showProgress();
  if (cancelled) return true;
  mappedInput.update();
  cancelled = TouchHeaderBackButton::wasTapped(mappedInput, renderer) || mappedInput.wasHomeGesture() ||
              mappedInput.isPressed(MappedInputManager::Button::Back) ||
              mappedInput.wasPressed(MappedInputManager::Button::Back) ||
              mappedInput.wasReleased(MappedInputManager::Button::Back);
  return cancelled;
}

void NewsUpdateActivity::runUpdate() {
  NewsEngine::Job job = NewsEngine::prepare();
  if (!currentDateTime(job.now)) {
    // Without a date the edition still works; it is just named by build time.
    job.now = {};
    job.now.date.year = 2026;
    job.now.date.month = 1;
    job.now.date.day = 1;
  }

  NewsEngine::Callbacks callbacks;
  callbacks.onProgress = [this](const NewsEngine::Progress& progress) {
    latestProgress = progress;
    progressChanged = true;
    showProgress();
  };
  callbacks.shouldCancel = [this] { return pollCancel(); };
  const NewsEngine::Result result = NewsEngine::build(job, callbacks);

  std::string path;
  switch (result.outcome) {
    case NewsEngine::Outcome::Ready:
      path = NewsEngine::publish(job, result);
      if (!path.empty()) {
        openEdition(path);
        return;
      }
      state = State::Failed;
      break;
    case NewsEngine::Outcome::Cancelled:
      finish();
      return;
    case NewsEngine::Outcome::NothingNew:
      state = State::NothingNew;
      break;
    case NewsEngine::Outcome::NoArticles:
      state = State::NoArticles;
      break;
    case NewsEngine::Outcome::Failed:
      state = State::Failed;
      break;
  }
  requestUpdate();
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
  const std::string path = NewsStore::latestEditionPath();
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
      if (shownProgress.building) {
        renderer.drawCenteredText(UI_12_FONT_ID, midY, tr(STR_NEWS_BUILDING), true, EpdFontFamily::BOLD);
      } else if (shownProgress.source == 0) {
        renderer.drawCenteredText(UI_12_FONT_ID, midY, tr(STR_NEWS_UPDATING), true, EpdFontFamily::BOLD);
      } else {
        renderer.drawCenteredText(UI_12_FONT_ID, midY - 30, tr(STR_NEWS_UPDATING), true, EpdFontFamily::BOLD);
        char progress[48];
        snprintf(progress, sizeof(progress), tr(STR_NEWS_FEED_PROGRESS), static_cast<unsigned>(shownProgress.source),
                 static_cast<unsigned>(shownProgress.sourceCount));
        renderer.drawCenteredText(UI_10_FONT_ID, midY + 5, progress);
        const std::string name =
            renderer.truncatedText(UI_10_FONT_ID, shownProgress.sourceName.c_str(), renderer.getScreenWidth() - 40);
        renderer.drawCenteredText(UI_10_FONT_ID, midY + 35, name.c_str());
        if (shownProgress.story > 0) {
          char story[64];
          snprintf(story, sizeof(story), tr(STR_NEWS_STORY_PROGRESS), static_cast<unsigned>(shownProgress.story),
                   static_cast<unsigned>(shownProgress.storyCount));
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

  if (state != State::WifiSelection) {
    const auto labels = state == State::Updating
                            ? mappedInput.mapLabels(tr(STR_CANCEL), "", "", "")
                            : mappedInput.mapLabels(mappedInput.withBackArrow(tr(STR_BACK)),
                                                    state == State::NothingNew ? tr(STR_OPEN) : "", "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  }

  renderer.displayBuffer(screenTransitionRefresh.modeFor(static_cast<uint8_t>(state)));
}
