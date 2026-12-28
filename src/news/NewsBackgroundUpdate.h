#pragma once

#include <atomic>
#include <cstdint>
#include <string>

#include "NewsEngine.h"

// Updates News on a task of its own, so the reader stays usable meanwhile.
// Only on boards with FLUIDEZ_APP_BACKGROUND_NEWS; the others lack the memory
// to run the radio and TLS beside the app and keep the NewsUpdateActivity
// screen.
//
// Call everything here from the main task. The worker only downloads and
// writes a temporary file; poll() puts the edition in place.
class NewsBackgroundUpdate {
 public:
  enum class Status : uint8_t { Idle, Running, Ready, NothingNew, NoArticles, NoWifi, Failed };

  static NewsBackgroundUpdate& instance();

  // Starts an update. False when this device, its memory, its clock or its
  // saved networks do not allow one, and after no saved network answered; the
  // caller then opens the update screen, which can ask for a network.
  bool start();
  // Asks a running update to stop; poll() reports when it has.
  void cancel() { cancelRequested.store(true, std::memory_order_relaxed); }

  bool running() const { return phase.load(std::memory_order_acquire) == Phase::Working; }
  // True while there is a result for poll() to handle.
  bool finished() const { return phase.load(std::memory_order_acquire) == Phase::Done; }
  Status status() const { return currentStatus; }
  // Changes with status(), so a screen knows when to repaint.
  uint32_t generation() const { return statusGeneration; }
  // Forgets the outcome of the last update once the reader has seen it.
  void acknowledge();

  // Puts a finished edition in place. openBookPath is the book in the reader,
  // or empty: while it is an edition the swap waits, because it would replace
  // or delete the file being read.
  void poll(const std::string& openBookPath);
  // Stops an update and waits until Wi-Fi and the SD card are free. Call it
  // before anything else uses the radio and before sleeping or restarting.
  // publishFinished keeps an edition that was only waiting for poll(); the
  // caller must not hold the render lock then.
  void stop(bool publishFinished = false);

 private:
  enum class Phase : uint8_t { None, Working, Done };

  NewsBackgroundUpdate() = default;
  static void taskEntry(void* context);
  void run();
  bool connectToSavedNetwork() const;
  void finish();
  void setStatus(Status next);

  std::atomic<Phase> phase{Phase::None};
  std::atomic<bool> cancelRequested{false};
  // Owned by the worker while Working and by the main task otherwise.
  NewsEngine::Job job;
  NewsEngine::Result result;
  bool wifiFailed = false;

  Status currentStatus = Status::Idle;
  uint32_t statusGeneration = 0;
};
