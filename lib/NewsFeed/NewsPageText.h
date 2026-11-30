#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Pulls the story text out of a news web page while it downloads, for feeds
// that only publish a short preview. Memory stays bounded by the text kept,
// never by the page size: only <p> paragraphs are collected, and the page is
// abandoned as soon as enough story text was found.
namespace news {

class ArticlePageExtractor {
 public:
  // wantedChars: how much story text is enough to stop reading the page.
  explicit ArticlePageExtractor(size_t wantedChars);

  // Feeds the next chunk of the page. Returns false once enough text was
  // collected (or the page is too long), so the download can stop early.
  bool write(const uint8_t* data, size_t length);

  // Story paragraphs, best container first: text inside <article>, else inside
  // <main>, else the whole page. Empty when no container held enough prose.
  std::vector<std::string> takeParagraphs();

  size_t bytesSeen() const { return bytesSeen_; }

 private:
  enum class Mode : uint8_t { Text, Tag, Comment, Raw };
  enum Level : uint8_t { PAGE = 0, MAIN = 1, ARTICLE = 2, LEVELS = 3 };

  struct Container {
    uint8_t tag;
    bool junk;
    Level level;
  };

  void onText(uint8_t byte);
  void onTag();
  void startParagraph();
  void endParagraph();
  bool inJunk() const { return !stack_.empty() && stack_.back().junk; }
  Level currentLevel() const { return stack_.empty() ? PAGE : stack_.back().level; }
  bool done() const { return storyClosed_ || chars_[ARTICLE] >= wanted_ || bytesSeen_ >= kMaxPageBytes; }

  static constexpr size_t kMaxPageBytes = 1536 * 1024;
  static constexpr size_t kMaxTagBytes = 768;
  static constexpr size_t kMaxParagraphBytes = 6 * 1024;
  static constexpr size_t kMaxStack = 96;

  size_t wanted_;
  size_t budget_;  // Text kept per level; a little over wanted_ for summarize().
  size_t bytesSeen_ = 0;
  Mode mode_ = Mode::Text;
  std::string tag_;
  char quote_ = 0;
  uint8_t commentDashes_ = 0;
  std::string rawEnd_;  // "</script" while inside a raw-text element.
  size_t rawMatched_ = 0;
  bool windows1252_ = false;
  bool capturing_ = false;
  bool storyClosed_ = false;  // An <article> with enough text ended; the rest is page furniture.
  Level captureLevel_ = PAGE;
  std::string paragraph_;
  std::vector<Container> stack_;
  std::vector<std::string> kept_[LEVELS];
  size_t chars_[LEVELS] = {0, 0, 0};
};

}  // namespace news
