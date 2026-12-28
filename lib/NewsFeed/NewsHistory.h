#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace news {

// Date in an edition's file name as yyyymmdd, e.g. 20261130 for
// "/Notícias/Notícias 2026-11-30.epub"; 0 when there is no valid date.
uint32_t editionDay(const std::string& path);

// Links of the stories that editions carried, as CRC-32 hashes. Stories from
// the current day are kept apart from older ones: an update later the same
// day rebuilds the day's edition with all of today's stories, leaving out only
// those that earlier days already had.
//
// Stored as "NWH2" + uint32 day (yyyymmdd) + uint16 today count + uint16 older
// count + the hashes (today first), little endian. "NWH1" files (one list,
// no day) load as older stories.
class StoryHistory {
 public:
  static constexpr size_t MAX_ENTRIES = 1024;

  // Accepts the bytes of a saved history; unknown or damaged data starts empty.
  void load(const std::string& bytes);
  std::string serialize() const;

  // Moves the stories of an earlier day to the older list when day changes.
  void startDay(uint32_t day);
  // True when an earlier day's edition already had the story.
  bool seenBefore(uint32_t hash) const;
  // Records the stories of today's edition.
  void addToday(const std::vector<uint32_t>& hashes);

  uint32_t day() const { return day_; }
  size_t size() const { return today_.size() + older_.size(); }

 private:
  void trim();

  uint32_t day_ = 0;
  std::vector<uint32_t> today_;
  std::vector<uint32_t> older_;
};

}  // namespace news
