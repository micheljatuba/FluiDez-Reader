#include "NewsFeedParser.h"

#include <XmlParserUtils.h>

#include <algorithm>
#include <cstring>
#include <utility>

namespace news {
namespace {

// Raw (HTML) bytes kept per field. The longest summary is about 9 KB of text,
// which 24 KB of article HTML covers; the limits keep one item well inside
// the heap of boards without PSRAM.
constexpr size_t MAX_TITLE_BYTES = 400;
constexpr size_t MAX_LINK_BYTES = 1024;
constexpr size_t MAX_DATE_BYTES = 64;
constexpr size_t MAX_AUTHOR_BYTES = 160;
constexpr size_t MAX_SUMMARY_BYTES = 12 * 1024;
constexpr size_t MAX_CONTENT_BYTES = 24 * 1024;

// Windows-1252 code points for bytes 0x80..0x9F (undefined bytes map to U+FFFD).
constexpr uint16_t kCp1252High[32] = {
    0x20AC, 0xFFFD, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160,
    0x2039, 0x0152, 0xFFFD, 0x017D, 0xFFFD, 0xFFFD, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022,
    0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0xFFFD, 0x017E, 0x0178,
};

bool equalsIgnoreCase(const char* a, const char* b) {
  for (; *a && *b; ++a, ++b) {
    const char ca = static_cast<char>(*a >= 'A' && *a <= 'Z' ? *a - 'A' + 'a' : *a);
    const char cb = static_cast<char>(*b >= 'A' && *b <= 'Z' ? *b - 'A' + 'a' : *b);
    if (ca != cb) return false;
  }
  return *a == *b;
}

// Splits "prefix:local" into its parts; prefix is empty without a colon.
void splitName(const char* name, std::string& prefix, const char*& local) {
  const char* colon = std::strchr(name, ':');
  if (colon) {
    prefix.assign(name, static_cast<size_t>(colon - name));
    local = colon + 1;
  } else {
    prefix.clear();
    local = name;
  }
}

const char* attribute(const XML_Char** atts, const char* name) {
  for (int i = 0; atts && atts[i]; i += 2) {
    if (std::strcmp(atts[i], name) == 0) return atts[i + 1];
  }
  return nullptr;
}

}  // namespace

NewsFeedParser::NewsFeedParser(ItemCallback onItem) : onItem_(std::move(onItem)) {
  parser_ = XML_ParserCreate(nullptr);
  if (!parser_) {
    failed_ = true;
    return;
  }
  XML_SetUserData(parser_, this);
  XML_SetElementHandler(parser_, &NewsFeedParser::onStart, &NewsFeedParser::onEnd);
  XML_SetCharacterDataHandler(parser_, &NewsFeedParser::onText);
  XML_SetUnknownEncodingHandler(parser_, &NewsFeedParser::onUnknownEncoding, nullptr);
}

NewsFeedParser::~NewsFeedParser() { destroyXmlParser(parser_); }

bool NewsFeedParser::write(const uint8_t* data, const size_t length) {
  if (!parser_ || stopped_ || failed_) return false;
  if (length == 0) return true;
  if (XML_Parse(parser_, reinterpret_cast<const char*>(data), static_cast<int>(length), XML_FALSE) ==
      XML_STATUS_ERROR) {
    // A callback-requested stop surfaces as XML_ERROR_ABORTED.
    if (!stopped_) failed_ = true;
    return false;
  }
  return !stopped_;
}

bool NewsFeedParser::finish() {
  if (!parser_) return false;
  if (stopped_) return true;
  if (failed_) return false;
  if (XML_Parse(parser_, nullptr, 0, XML_TRUE) == XML_STATUS_ERROR) {
    if (!stopped_) failed_ = true;
  }
  return !failed_;
}

void XMLCALL NewsFeedParser::onStart(void* user, const XML_Char* name, const XML_Char** atts) {
  static_cast<NewsFeedParser*>(user)->startElement(name, atts);
}

void XMLCALL NewsFeedParser::onEnd(void* user, const XML_Char* name) {
  static_cast<NewsFeedParser*>(user)->endElement(name);
}

void XMLCALL NewsFeedParser::onText(void* user, const XML_Char* text, const int length) {
  auto* self = static_cast<NewsFeedParser*>(user);
  if (self->ignoreDepth_ != 0) return;
  std::string* target = self->fieldTarget();
  if (!target || length <= 0) return;
  const size_t limit = self->fieldLimit();
  if (target->size() >= limit) return;
  target->append(text, std::min(static_cast<size_t>(length), limit - target->size()));
}

int XMLCALL NewsFeedParser::onUnknownEncoding(void*, const XML_Char* name, XML_Encoding* info) {
  const bool cp1252 =
      equalsIgnoreCase(name, "windows-1252") || equalsIgnoreCase(name, "cp1252") || equalsIgnoreCase(name, "x-cp1252");
  const bool latin9 = equalsIgnoreCase(name, "iso-8859-15") || equalsIgnoreCase(name, "latin9");
  if (!cp1252 && !latin9) return XML_STATUS_ERROR;
  for (int i = 0; i < 256; ++i) info->map[i] = i;
  if (cp1252) {
    for (int i = 0; i < 32; ++i) info->map[0x80 + i] = kCp1252High[i];
  } else {
    info->map[0xA4] = 0x20AC;
    info->map[0xA6] = 0x0160;
    info->map[0xA8] = 0x0161;
    info->map[0xB4] = 0x017D;
    info->map[0xB8] = 0x017E;
    info->map[0xBC] = 0x0152;
    info->map[0xBD] = 0x0153;
    info->map[0xBE] = 0x0178;
  }
  info->data = nullptr;
  info->convert = nullptr;
  info->release = nullptr;
  return XML_STATUS_OK;
}

std::string* NewsFeedParser::fieldTarget() {
  switch (field_) {
    case Field::Title:
      return &item_.title;
    case Field::Link:
      return &item_.link;
    case Field::Date:
      return &item_.date;
    case Field::Author:
      return &item_.author;
    case Field::Summary:
      return &item_.summary;
    case Field::Content:
      return &item_.content;
    case Field::ChannelTitle:
      return &channelTitle_;
    case Field::None:
    default:
      return nullptr;
  }
}

size_t NewsFeedParser::fieldLimit() const {
  switch (field_) {
    case Field::Title:
    case Field::ChannelTitle:
      return MAX_TITLE_BYTES;
    case Field::Link:
      return MAX_LINK_BYTES;
    case Field::Date:
      return MAX_DATE_BYTES;
    case Field::Author:
      return MAX_AUTHOR_BYTES;
    case Field::Summary:
      return MAX_SUMMARY_BYTES;
    case Field::Content:
      return MAX_CONTENT_BYTES;
    case Field::None:
    default:
      return 0;
  }
}

void NewsFeedParser::startElement(const char* name, const XML_Char** atts) {
  ++depth_;
  std::string prefix;
  const char* local = nullptr;
  splitName(name, prefix, local);

  if (depth_ == 1) {
    recognized_ = std::strcmp(local, "rss") == 0 || std::strcmp(local, "RDF") == 0 || std::strcmp(local, "feed") == 0;
    return;
  }

  // Inline XHTML inside Atom content: keep block structure as tags so the
  // text helper can split paragraphs.
  if (field_ == Field::Summary || field_ == Field::Content) {
    std::string* target = fieldTarget();
    if (target->size() + std::strlen(local) + 2 < fieldLimit()) {
      target->push_back('<');
      target->append(local);
      target->push_back('>');
    }
    return;
  }
  if (field_ != Field::None) {
    // Atom <author> holds <name>, <email> and <uri>; keep only the name.
    if (field_ == Field::Author && ignoreDepth_ == 0 && std::strcmp(local, "name") != 0) ignoreDepth_ = depth_;
    return;
  }

  const bool plain = prefix.empty() || prefix == "atom";
  if (itemDepth_ == 0) {
    if (plain && (std::strcmp(local, "item") == 0 || std::strcmp(local, "entry") == 0)) {
      itemDepth_ = depth_;
      item_ = NewsItem{};
      atomLinkChosen_ = false;
      return;
    }
    if (plain && channelTitle_.empty() && std::strcmp(local, "title") == 0 && depth_ <= 3) {
      field_ = Field::ChannelTitle;
      fieldDepth_ = depth_;
    }
    return;
  }

  Field field = Field::None;
  if (plain && std::strcmp(local, "title") == 0 && depth_ == itemDepth_ + 1) {
    field = Field::Title;
  } else if (plain && std::strcmp(local, "link") == 0 && depth_ == itemDepth_ + 1) {
    const char* href = attribute(atts, "href");
    if (href) {
      // Atom: prefer rel="alternate" (or no rel) over enclosures and replies.
      const char* rel = attribute(atts, "rel");
      const bool alternate = !rel || std::strcmp(rel, "alternate") == 0;
      if (alternate && !atomLinkChosen_) {
        item_.link.assign(href, std::min(std::strlen(href), MAX_LINK_BYTES));
        atomLinkChosen_ = true;
      }
    } else {
      field = Field::Link;
    }
  } else if ((plain && (std::strcmp(local, "pubDate") == 0 || std::strcmp(local, "published") == 0 ||
                        std::strcmp(local, "updated") == 0)) ||
             (prefix == "dc" && std::strcmp(local, "date") == 0)) {
    // Keep the first date: <published> precedes <updated> in most Atom feeds.
    if (item_.date.empty()) field = Field::Date;
  } else if ((prefix == "dc" && std::strcmp(local, "creator") == 0) ||
             (plain && std::strcmp(local, "author") == 0 && depth_ == itemDepth_ + 1) ||
             (plain && std::strcmp(local, "name") == 0 && depth_ == itemDepth_ + 2)) {
    if (item_.author.empty()) field = Field::Author;
  } else if (plain && (std::strcmp(local, "description") == 0 || std::strcmp(local, "summary") == 0)) {
    field = Field::Summary;
  } else if ((prefix == "content" && std::strcmp(local, "encoded") == 0) ||
             (plain && std::strcmp(local, "content") == 0)) {
    field = Field::Content;
  }
  if (field != Field::None) {
    field_ = field;
    fieldDepth_ = depth_;
  }
}

void NewsFeedParser::endElement(const char* name) {
  if (ignoreDepth_ != 0 && depth_ == ignoreDepth_) ignoreDepth_ = 0;
  if (field_ != Field::None && depth_ == fieldDepth_) {
    field_ = Field::None;
  } else if (field_ == Field::Summary || field_ == Field::Content) {
    const char* colon = std::strchr(name, ':');
    const char* local = colon ? colon + 1 : name;
    std::string* target = fieldTarget();
    if (target->size() + std::strlen(local) + 3 < fieldLimit()) {
      target->append("</");
      target->append(local);
      target->push_back('>');
    }
  } else if (itemDepth_ != 0 && depth_ == itemDepth_) {
    itemDepth_ = 0;
    ++itemCount_;
    if (onItem_ && !onItem_(item_)) {
      stopped_ = true;
      XML_StopParser(parser_, XML_FALSE);
    }
    item_ = NewsItem{};
  }
  --depth_;
}

}  // namespace news
