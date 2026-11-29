#pragma once

#include <expat.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

namespace news {

struct NewsItem {
  std::string title;
  std::string link;
  std::string date;  // As written in the feed (RFC 822 or ISO 8601).
  std::string author;
  std::string summary;  // RSS <description> or Atom <summary>; may contain HTML.
  std::string content;  // RSS <content:encoded> or Atom <content>; may contain HTML.
};

// Streaming RSS 2.0 / Atom parser. Bytes are fed as they arrive from the
// network; each finished item is handed to the callback and then discarded,
// so memory stays bounded by one item no matter how long the feed is.
// Windows-1252 and ISO-8859-15 feeds are accepted besides expat's built-in
// encodings, since many Portuguese-language sites still publish them.
class NewsFeedParser {
 public:
  // Return false from the callback to stop parsing (for example once enough
  // items were collected); write() then reports stopped().
  using ItemCallback = std::function<bool(NewsItem& item)>;

  explicit NewsFeedParser(ItemCallback onItem);
  ~NewsFeedParser();
  NewsFeedParser(const NewsFeedParser&) = delete;
  NewsFeedParser& operator=(const NewsFeedParser&) = delete;

  // Feeds the next chunk. Returns false once parsing stopped or failed.
  bool write(const uint8_t* data, size_t length);
  // Signals the end of the document. Returns false on a parse error.
  bool finish();

  bool stopped() const { return stopped_; }
  bool failed() const { return failed_; }
  // True when the document was recognized as RSS or Atom.
  bool recognized() const { return recognized_; }
  const std::string& channelTitle() const { return channelTitle_; }
  size_t itemCount() const { return itemCount_; }

 private:
  enum class Field : uint8_t { None, Title, Link, Date, Author, Summary, Content, ChannelTitle };

  static void XMLCALL onStart(void* user, const XML_Char* name, const XML_Char** atts);
  static void XMLCALL onEnd(void* user, const XML_Char* name);
  static void XMLCALL onText(void* user, const XML_Char* text, int length);
  static int XMLCALL onUnknownEncoding(void* user, const XML_Char* name, XML_Encoding* info);

  void startElement(const char* name, const XML_Char** atts);
  void endElement(const char* name);
  std::string* fieldTarget();
  size_t fieldLimit() const;

  XML_Parser parser_ = nullptr;
  ItemCallback onItem_;
  NewsItem item_;
  std::string channelTitle_;
  Field field_ = Field::None;
  int depth_ = 0;
  int fieldDepth_ = 0;
  int itemDepth_ = 0;    // Depth of the open <item>/<entry>, 0 when outside one.
  int ignoreDepth_ = 0;  // Text below this depth is skipped (Atom author <email>/<uri>).
  bool atomLinkChosen_ = false;
  bool stopped_ = false;
  bool failed_ = false;
  bool recognized_ = false;
  size_t itemCount_ = 0;
};

}  // namespace news
