#include "NewsHistory.h"

#include <algorithm>
#include <cstdio>

namespace news {
namespace {

constexpr char kMagicV1[4] = {'N', 'W', 'H', '1'};
constexpr char kMagicV2[4] = {'N', 'W', 'H', '2'};
constexpr size_t kHeaderV1 = 4 + 2;
constexpr size_t kHeaderV2 = 4 + 4 + 2 + 2;

uint32_t readU32(const std::string& bytes, const size_t at) {
  return static_cast<uint32_t>(static_cast<uint8_t>(bytes[at])) |
         static_cast<uint32_t>(static_cast<uint8_t>(bytes[at + 1])) << 8 |
         static_cast<uint32_t>(static_cast<uint8_t>(bytes[at + 2])) << 16 |
         static_cast<uint32_t>(static_cast<uint8_t>(bytes[at + 3])) << 24;
}

size_t readU16(const std::string& bytes, const size_t at) {
  return static_cast<uint8_t>(bytes[at]) | static_cast<size_t>(static_cast<uint8_t>(bytes[at + 1])) << 8;
}

void appendU16(std::string& out, const size_t value) {
  out += static_cast<char>(value & 0xFF);
  out += static_cast<char>((value >> 8) & 0xFF);
}

void appendU32(std::string& out, const uint32_t value) {
  for (int shift = 0; shift < 32; shift += 8) out += static_cast<char>((value >> shift) & 0xFF);
}

bool contains(const std::vector<uint32_t>& list, const uint32_t hash) {
  return std::find(list.begin(), list.end(), hash) != list.end();
}

void readHashes(const std::string& bytes, size_t at, const size_t count, std::vector<uint32_t>& out) {
  out.reserve(count);
  for (size_t i = 0; i < count; ++i, at += 4) out.push_back(readU32(bytes, at));
}

}  // namespace

uint32_t editionDay(const std::string& path) {
  const size_t slash = path.rfind('/');
  const size_t space = path.find(' ', slash == std::string::npos ? 0 : slash + 1);
  if (space == std::string::npos) return 0;
  unsigned year = 0, month = 0, day = 0;
  if (sscanf(path.c_str() + space + 1, "%4u-%2u-%2u", &year, &month, &day) != 3) return 0;
  if (month < 1 || month > 12 || day < 1 || day > 31) return 0;
  return year * 10000u + month * 100u + day;
}

void StoryHistory::load(const std::string& bytes) {
  day_ = 0;
  today_.clear();
  older_.clear();
  if (bytes.size() >= kHeaderV1 && std::equal(kMagicV1, kMagicV1 + 4, bytes.begin())) {
    const size_t count = readU16(bytes, 4);
    if (count <= MAX_ENTRIES && bytes.size() == kHeaderV1 + count * 4) readHashes(bytes, kHeaderV1, count, older_);
    return;
  }
  if (bytes.size() < kHeaderV2 || !std::equal(kMagicV2, kMagicV2 + 4, bytes.begin())) return;
  const size_t todayCount = readU16(bytes, 8);
  const size_t olderCount = readU16(bytes, 10);
  if (todayCount + olderCount > MAX_ENTRIES || bytes.size() != kHeaderV2 + (todayCount + olderCount) * 4) return;
  day_ = readU32(bytes, 4);
  readHashes(bytes, kHeaderV2, todayCount, today_);
  readHashes(bytes, kHeaderV2 + todayCount * 4, olderCount, older_);
}

std::string StoryHistory::serialize() const {
  std::string out(kMagicV2, sizeof(kMagicV2));
  out.reserve(kHeaderV2 + size() * 4);
  appendU32(out, day_);
  appendU16(out, today_.size());
  appendU16(out, older_.size());
  for (const uint32_t hash : today_) appendU32(out, hash);
  for (const uint32_t hash : older_) appendU32(out, hash);
  return out;
}

void StoryHistory::startDay(const uint32_t day) {
  if (day == day_) return;
  for (const uint32_t hash : today_) {
    if (!contains(older_, hash)) older_.push_back(hash);
  }
  today_.clear();
  day_ = day;
  trim();
}

bool StoryHistory::seenBefore(const uint32_t hash) const { return contains(older_, hash); }

void StoryHistory::addToday(const std::vector<uint32_t>& hashes) {
  for (const uint32_t hash : hashes) {
    if (!contains(today_, hash)) today_.push_back(hash);
  }
  trim();
}

void StoryHistory::trim() {
  // Today's stories are never dropped; the oldest of earlier days go first.
  if (today_.size() > MAX_ENTRIES) today_.erase(today_.begin(), today_.end() - MAX_ENTRIES);
  const size_t room = MAX_ENTRIES - today_.size();
  if (older_.size() > room) older_.erase(older_.begin(), older_.end() - room);
}

}  // namespace news
