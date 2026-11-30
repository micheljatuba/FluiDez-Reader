#include "NewsHistory.h"

#include <algorithm>

namespace news {
namespace {

constexpr char kMagic[4] = {'N', 'W', 'H', '1'};
constexpr size_t kHeaderBytes = sizeof(kMagic) + 2;

uint32_t readU32(const std::string& bytes, const size_t at) {
  return static_cast<uint32_t>(static_cast<uint8_t>(bytes[at])) |
         static_cast<uint32_t>(static_cast<uint8_t>(bytes[at + 1])) << 8 |
         static_cast<uint32_t>(static_cast<uint8_t>(bytes[at + 2])) << 16 |
         static_cast<uint32_t>(static_cast<uint8_t>(bytes[at + 3])) << 24;
}

}  // namespace

void StoryHistory::load(const std::string& bytes) {
  hashes_.clear();
  if (bytes.size() < kHeaderBytes || !std::equal(kMagic, kMagic + sizeof(kMagic), bytes.begin())) return;
  const size_t count = static_cast<uint8_t>(bytes[4]) | static_cast<size_t>(static_cast<uint8_t>(bytes[5])) << 8;
  if (count > MAX_ENTRIES || bytes.size() != kHeaderBytes + count * 4) return;
  hashes_.reserve(count);
  for (size_t i = 0; i < count; ++i) hashes_.push_back(readU32(bytes, kHeaderBytes + i * 4));
}

std::string StoryHistory::serialize() const {
  std::string out(kMagic, sizeof(kMagic));
  out.reserve(kHeaderBytes + hashes_.size() * 4);
  out += static_cast<char>(hashes_.size() & 0xFF);
  out += static_cast<char>((hashes_.size() >> 8) & 0xFF);
  for (const uint32_t hash : hashes_) {
    for (int shift = 0; shift < 32; shift += 8) out += static_cast<char>((hash >> shift) & 0xFF);
  }
  return out;
}

bool StoryHistory::contains(const uint32_t hash) const {
  return std::find(hashes_.begin(), hashes_.end(), hash) != hashes_.end();
}

void StoryHistory::add(const std::vector<uint32_t>& hashes) {
  for (const uint32_t hash : hashes) {
    if (!contains(hash)) hashes_.push_back(hash);
  }
  if (hashes_.size() > MAX_ENTRIES) hashes_.erase(hashes_.begin(), hashes_.end() - MAX_ENTRIES);
}

}  // namespace news
