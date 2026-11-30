#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace news {

// Links of the stories that earlier editions carried, as CRC-32 hashes, so a
// new edition can leave them out. Oldest entries drop off once the history is
// full. Stored as "NWH1" + uint16 count + uint32 hashes, little endian.
class StoryHistory {
 public:
  static constexpr size_t MAX_ENTRIES = 1024;

  // Accepts the bytes of a saved history; unknown or damaged data starts empty.
  void load(const std::string& bytes);
  std::string serialize() const;

  bool contains(uint32_t hash) const;
  // Appends the hashes of a new edition, dropping the oldest beyond MAX_ENTRIES.
  void add(const std::vector<uint32_t>& hashes);
  size_t size() const { return hashes_.size(); }

 private:
  std::vector<uint32_t> hashes_;
};

}  // namespace news
