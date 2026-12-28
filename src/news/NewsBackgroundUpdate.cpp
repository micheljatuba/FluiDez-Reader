#include "NewsBackgroundUpdate.h"

#include <Arduino.h>
#include <HalClock.h>
#include <HalPowerManager.h>
#include <Logging.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <utility>
#include <vector>

#include "AppCapabilities.h"
#include "FluiDezSettings.h"
#include "NewsStore.h"
#include "WifiCredentialStore.h"
#include "activities/RenderLock.h"

namespace {

// The update screen does the same work on the main task's 8 KB. This task also
// connects to Wi-Fi, and nobody is there to see it overflow.
constexpr uint32_t TASK_STACK_BYTES = 16384;
// Internal memory the radio, lwIP and this task take while the app keeps
// running. Buffers over 4 KB go to PSRAM.
constexpr uint32_t MIN_FREE_INTERNAL = 96 * 1024;
constexpr uint32_t MIN_INTERNAL_BLOCK = 32 * 1024;
constexpr uint32_t STOP_TIMEOUT_MS = 3000;
// The worker shares core 0 with the radio and its idle watchdog.
constexpr uint32_t YIELD_EVERY_MS = 25;

void turnWifiOff() {
#ifndef SIMULATOR
  WiFi.disconnect(false);
  delay(30);
  WiFi.mode(WIFI_OFF);
#endif
}

}  // namespace

NewsBackgroundUpdate& NewsBackgroundUpdate::instance() {
  static NewsBackgroundUpdate update;
  return update;
}

bool NewsBackgroundUpdate::start() {
#if !FLUIDEZ_APP_BACKGROUND_NEWS
  return false;
#else
  if (phase.load(std::memory_order_acquire) != Phase::None) return true;
  // Trying again would fail the same way; the update screen lists networks.
  if (currentStatus == Status::NoWifi) {
    setStatus(Status::Idle);
    return false;
  }
#ifndef SIMULATOR
  if (!psramFound() || WiFi.getMode() != WIFI_MODE_NULL || WIFI_STORE.getCredentialCount() == 0) return false;
#endif

  ReadingStatsDateTime now;
  if (!halClock.isAvailable() || !SETTINGS.clockDateHasBeenSynced || !getCurrentLocalReadingStatsDateTime(now)) {
    return false;  // The update screen sets the clock from the network.
  }
  if (ESP.getFreeHeap() < MIN_FREE_INTERNAL || ESP.getMaxAllocHeap() < MIN_INTERNAL_BLOCK) {
    LOG_INF("NEWS", "Not enough memory to update in the background (free=%u maxAlloc=%u)", ESP.getFreeHeap(),
            ESP.getMaxAllocHeap());
    return false;
  }

  job = NewsEngine::prepare();
  if (job.feeds.empty()) return false;
  job.now = now;
  result = {};
  wifiFailed = false;
  cancelRequested.store(false, std::memory_order_relaxed);
  phase.store(Phase::Working, std::memory_order_release);

  // Input, drawing and page layout run on core 1.
  if (xTaskCreatePinnedToCore(taskEntry, "NewsUpdate", TASK_STACK_BYTES, this, 1, nullptr, 0) != pdPASS) {
    LOG_ERR("NEWS", "Cannot start the background update");
    phase.store(Phase::None, std::memory_order_release);
    job = {};
    return false;
  }
  LOG_INF("NEWS", "Background update started (free=%u maxAlloc=%u)", ESP.getFreeHeap(), ESP.getMaxAllocHeap());
  setStatus(Status::Running);
  return true;
#endif
}

void NewsBackgroundUpdate::taskEntry(void* context) {
  static_cast<NewsBackgroundUpdate*>(context)->run();
#ifndef SIMULATOR
  vTaskDelete(nullptr);
#endif
}

bool NewsBackgroundUpdate::connectToSavedNetwork() const {
#ifdef SIMULATOR
  return true;
#else
  constexpr uint32_t CONNECT_TIMEOUT_MS = 12000;
  // The last network first, then the other saved ones.
  std::vector<WifiCredential> networks;
  const std::string last = WIFI_STORE.getLastConnectedSsid();
  const size_t count = WIFI_STORE.getCredentialCount();
  networks.reserve(count + 1);
  if (!last.empty()) {
    if (auto credential = WIFI_STORE.findCredential(last)) networks.push_back(std::move(*credential));
  }
  for (size_t i = 0; i < count; ++i) {
    auto credential = WIFI_STORE.getCredentialAt(i);
    if (credential && credential->ssid != last) networks.push_back(std::move(*credential));
  }

  WiFi.persistent(false);  // Credentials belong to WifiCredentialStore.
  if (!WiFi.mode(WIFI_STA)) return false;
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  for (const auto& network : networks) {
    WiFi.disconnect(false, false, 1000);
    delay(100);
    WiFi.begin(network.ssid.c_str(), network.password.empty() ? nullptr : network.password.c_str());
    const uint32_t startedAt = millis();
    while (millis() - startedAt < CONNECT_TIMEOUT_MS) {
      if (cancelRequested.load(std::memory_order_relaxed)) return false;
      if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) return true;
      delay(100);
    }
  }
  return false;
#endif
}

void NewsBackgroundUpdate::run() {
  {
    HalPowerManager::Lock powerLock;  // Wi-Fi needs the normal CPU frequency.
    if (connectToSavedNetwork()) {
      uint32_t lastYieldMs = millis();
      NewsEngine::Callbacks callbacks;
      callbacks.shouldCancel = [this, &lastYieldMs] {
        if (millis() - lastYieldMs >= YIELD_EVERY_MS) {
          delay(1);
          lastYieldMs = millis();
        }
        return cancelRequested.load(std::memory_order_relaxed);
      };
      result = NewsEngine::build(job, callbacks);
    } else {
      wifiFailed = !cancelRequested.load(std::memory_order_relaxed);
      result.outcome = wifiFailed ? NewsEngine::Outcome::Failed : NewsEngine::Outcome::Cancelled;
    }
    turnWifiOff();
  }
  LOG_INF("NEWS", "Background update finished (outcome=%d free=%u maxAlloc=%u stack=%u)",
          static_cast<int>(result.outcome), ESP.getFreeHeap(), ESP.getMaxAllocHeap(),
          static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  phase.store(Phase::Done, std::memory_order_release);
}

void NewsBackgroundUpdate::setStatus(const Status next) {
  if (currentStatus == next) return;
  currentStatus = next;
  ++statusGeneration;
}

void NewsBackgroundUpdate::acknowledge() {
  if (phase.load(std::memory_order_acquire) == Phase::None) currentStatus = Status::Idle;
}

void NewsBackgroundUpdate::finish() {
  Status next = Status::Failed;
  switch (result.outcome) {
    case NewsEngine::Outcome::Ready:
      next = NewsEngine::publish(job, result).empty() ? Status::Failed : Status::Ready;
      break;
    case NewsEngine::Outcome::NothingNew:
      next = Status::NothingNew;
      break;
    case NewsEngine::Outcome::NoArticles:
      next = result.noSourceAnswered ? Status::Failed : Status::NoArticles;
      break;
    case NewsEngine::Outcome::Cancelled:
      next = Status::Idle;
      break;
    case NewsEngine::Outcome::Failed:
      next = wifiFailed ? Status::NoWifi : Status::Failed;
      break;
  }
  job = {};
  result = {};
  phase.store(Phase::None, std::memory_order_release);
  setStatus(next);
}

void NewsBackgroundUpdate::poll(const std::string& openBookPath) {
  if (!finished()) return;
  if (result.outcome != NewsEngine::Outcome::Ready) {
    finish();
    return;
  }
  if (NewsStore::isEditionPath(openBookPath)) return;
  // A screen being drawn may be reading an edition that publishing deletes.
  // Try again on the next loop instead of holding up input.
  RenderLock lock(RenderLock::Mode::Try);
  if (lock.ownsLock()) finish();
}

void NewsBackgroundUpdate::stop(const bool publishFinished) {
  if (phase.load(std::memory_order_acquire) == Phase::None) return;
  cancel();
  const uint32_t startedAt = millis();
  bool radioOff = false;
  while (running()) {
    const uint32_t waitedMs = millis() - startedAt;
    if (waitedMs >= 2 * STOP_TIMEOUT_MS) {
      LOG_ERR("NEWS", "Background update did not stop in time");
      return;
    }
    if (!radioOff && waitedMs >= STOP_TIMEOUT_MS) {
      // Waiting for a server that does not answer; that ends without the radio.
      turnWifiOff();
      radioOff = true;
    }
    delay(10);
  }
  if (result.outcome == NewsEngine::Outcome::Ready) {
    if (publishFinished) {
      RenderLock lock;
      finish();
      return;
    }
    NewsEngine::discard();
    result.outcome = NewsEngine::Outcome::Cancelled;
  }
  finish();
}
