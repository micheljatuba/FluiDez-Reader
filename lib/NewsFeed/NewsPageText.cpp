#include "NewsPageText.h"

#include <cstring>
#include <iterator>
#include <utility>

#include "NewsText.h"

namespace news {
namespace {

// Elements tracked on the container stack. Their closing tags are reliable
// enough on news sites to know when a "related stories" box or the story
// body ends; inline tags and <p> are not tracked.
constexpr const char* kContainerTags[] = {"article", "main",   "div",    "section", "aside",
                                          "nav",     "header", "footer", "figure",  "form",
                                          "ul",      "ol",     "table",  "details", "blockquote"};
// Containers whose text is never the story itself.
constexpr const char* kJunkTags[] = {"aside", "nav", "header", "footer", "figure", "form", "table", "details"};
// Elements whose content is not HTML text at all.
constexpr const char* kRawTags[] = {"script", "style", "noscript", "svg", "template", "iframe", "textarea", "select"};
// Tags that end the paragraph being collected.
constexpr const char* kBreakTags[] = {"div",   "section", "article", "main",       "header",  "footer",
                                      "aside", "nav",     "figure",  "form",       "ul",      "ol",
                                      "li",    "table",   "tr",      "h1",         "h2",      "h3",
                                      "h4",    "h5",      "h6",      "blockquote", "details", "figcaption"};
// class/id words that mark promo boxes, share bars, comments and menus.
constexpr const char* kJunkWords[] = {
    "related",    "relacionad", "newsletter",  "share",      "compartilh", "social",    "comment",   "comentario",
    "promo",      "advert",     "publicidade", "banner",     "cookie",     "recommend", "recomend",  "leia-tambem",
    "leiatambem", "saiba-mais", "veja-tambem", "mais-lidas", "most-read",  "read-more", "subscribe", "sidebar",
    "breadcrumb", "menu",       "navigation",  "footer",     "twitter",    "instagram", "tiktok",    "preferred"};

// Short paragraphs containing these are photo credits and bylines, which
// news sites often put in plain <p> elements.
constexpr const char* kCreditMarkers[] = {"foto:", "imagem:", "editado por", "photo:", "image:"};
constexpr size_t kMaxCreditChars = 400;

constexpr size_t kMinParagraphChars = 40;
// A short opening line without final punctuation is a headline or kicker
// repeated in a <p>, not the first paragraph of the story.
constexpr size_t kMaxHeadlineChars = 120;
constexpr size_t kMinStoryChars = 400;

template <size_t N>
int indexOf(const char* const (&list)[N], const std::string& name) {
  for (size_t i = 0; i < N; ++i) {
    if (name == list[i]) return static_cast<int>(i);
  }
  return -1;
}

char lower(const char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }

bool isNameChar(const char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); }

std::string lowerCopy(const std::string& text) {
  std::string out(text);
  for (char& c : out) c = lower(c);
  return out;
}

// Value of attribute `name` ("class", "id") in a lowercased tag body.
std::string attributeValue(const std::string& tag, const char* name) {
  const size_t nameLength = strlen(name);
  size_t at = 0;
  while ((at = tag.find(name, at)) != std::string::npos) {
    const bool startsWord = at > 0 && (tag[at - 1] == ' ' || tag[at - 1] == '\t' || tag[at - 1] == '\n');
    size_t pos = at + nameLength;
    while (pos < tag.size() && tag[pos] == ' ') ++pos;
    if (!startsWord || pos >= tag.size() || tag[pos] != '=') {
      at += nameLength;
      continue;
    }
    ++pos;
    while (pos < tag.size() && tag[pos] == ' ') ++pos;
    if (pos >= tag.size()) return {};
    const char quote = tag[pos];
    if (quote == '"' || quote == '\'') {
      const size_t end = tag.find(quote, pos + 1);
      return tag.substr(pos + 1, end == std::string::npos ? std::string::npos : end - pos - 1);
    }
    const size_t end = tag.find_first_of(" \t\n/>", pos);
    return tag.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
  }
  return {};
}

bool hasJunkWord(const std::string& value) {
  if (value.empty()) return false;
  for (const char* word : kJunkWords) {
    if (value.find(word) != std::string::npos) return true;
  }
  return false;
}

bool hasJunkAttributes(const std::string& tag) {
  const std::string lowered = lowerCopy(tag);
  return hasJunkWord(attributeValue(lowered, "class")) || hasJunkWord(attributeValue(lowered, "id"));
}

bool isCredit(const std::string& paragraph) {
  if (paragraph.size() > kMaxCreditChars) return false;
  const std::string folded = foldForMatch(paragraph);
  for (const char* marker : kCreditMarkers) {
    if (folded.find(marker) != std::string::npos) return true;
  }
  return false;
}

bool endsSentence(const std::string& text) {
  if (text.empty()) return false;
  const char last = text.back();
  if (strchr(".!?:;\")", last) != nullptr) return true;
  // Closing curly quote and ellipsis.
  return text.size() >= 3 &&
         (text.compare(text.size() - 3, 3, "â") == 0 || text.compare(text.size() - 3, 3, "â¦") == 0);
}

}  // namespace

ArticlePageExtractor::ArticlePageExtractor(const size_t wantedChars)
    : wanted_(wantedChars), budget_(wantedChars + wantedChars / 2 + 1024) {
  stack_.reserve(32);
}

bool ArticlePageExtractor::write(const uint8_t* data, const size_t length) {
  if (done()) return false;
  bytesSeen_ += length;
  for (size_t i = 0; i < length; ++i) {
    const char c = static_cast<char>(data[i]);
    switch (mode_) {
      case Mode::Text:
        if (c == '<') {
          mode_ = Mode::Tag;
          tag_.clear();
          quote_ = 0;
        } else {
          onText(data[i]);
        }
        break;

      case Mode::Tag:
        if (tag_.empty() && !isNameChar(c) && c != '/' && c != '!' && c != '?') {
          // "a < b" in text: not a tag.
          mode_ = Mode::Text;
          if (capturing_) paragraph_ += "&lt;";
          onText(data[i]);
          break;
        }
        if (quote_ != 0) {
          if (c == quote_) quote_ = 0;
        } else if (c == '"' || c == '\'') {
          if (!tag_.empty() && tag_[0] != '!') quote_ = c;
        } else if (c == '>') {
          mode_ = Mode::Text;
          onTag();
          break;
        }
        if (tag_.size() < kMaxTagBytes) tag_ += c;
        if (tag_.size() == 3 && tag_ == "!--") {
          mode_ = Mode::Comment;
          commentDashes_ = 0;
        }
        break;

      case Mode::Comment:
        if (c == '-') {
          if (commentDashes_ < 2) ++commentDashes_;
        } else if (c == '>' && commentDashes_ >= 2) {
          mode_ = Mode::Text;
        } else {
          commentDashes_ = 0;
        }
        break;

      case Mode::Raw:
        if (lower(c) == rawEnd_[rawMatched_]) {
          if (++rawMatched_ == rawEnd_.size()) {
            // Finish the closing tag in Tag mode so its '>' is consumed.
            mode_ = Mode::Tag;
            tag_.assign(rawEnd_, 1, std::string::npos);
            quote_ = 0;
          }
        } else {
          rawMatched_ = c == '<' ? 1 : 0;
        }
        break;
    }
  }
  return !done();
}

void ArticlePageExtractor::onText(const uint8_t byte) {
  if (!capturing_ || paragraph_.size() >= kMaxParagraphBytes) return;
  if (windows1252_ && byte >= 0x80) {
    appendUtf8(paragraph_, windows1252ToUnicode(byte));
  } else {
    paragraph_ += static_cast<char>(byte);
  }
}

void ArticlePageExtractor::onTag() {
  if (tag_.empty() || tag_[0] == '!' || tag_[0] == '?') return;
  const bool closing = tag_[0] == '/';
  std::string name;
  for (size_t i = closing ? 1 : 0; i < tag_.size() && isNameChar(tag_[i]) && name.size() < 16; ++i) {
    name += lower(tag_[i]);
  }
  if (name.empty()) return;
  const bool selfClosing = tag_.back() == '/';

  if (!closing && name == "meta") {
    const std::string lowered = lowerCopy(tag_);
    if (lowered.find("charset") != std::string::npos &&
        (lowered.find("1252") != std::string::npos || lowered.find("8859-1") != std::string::npos ||
         lowered.find("latin1") != std::string::npos)) {
      windows1252_ = true;
    }
    return;
  }

  if (indexOf(kRawTags, name) >= 0) {
    if (!closing && !selfClosing) {
      mode_ = Mode::Raw;
      rawEnd_ = "</" + name;
      rawMatched_ = 0;
    }
    return;
  }

  if (name == "br") {
    if (capturing_) paragraph_ += "<br>";
    return;
  }
  if (name == "p") {
    endParagraph();
    if (!closing && !hasJunkAttributes(tag_)) startParagraph();
    return;
  }
  if (indexOf(kBreakTags, name) >= 0) endParagraph();

  const int container = indexOf(kContainerTags, name);
  if (container < 0 || selfClosing) return;
  const auto id = static_cast<uint8_t>(container);
  if (closing) {
    for (size_t i = stack_.size(); i > 0; --i) {
      if (stack_[i - 1].tag == id) {
        stack_.resize(i - 1);
        break;
      }
    }
    if (name == "article" && currentLevel() < ARTICLE) {
      endParagraph();
      storyClosed_ = chars_[ARTICLE] >= kMinStoryChars;
    }
    return;
  }
  if (stack_.size() >= kMaxStack) return;
  Container entry;
  entry.tag = id;
  Level level = currentLevel();
  const bool story = name == "article" || name == "main";
  if (name == "article") {
    level = ARTICLE;
  } else if (name == "main" && level < MAIN) {
    level = MAIN;
  }
  entry.level = level;
  // The story body wins over an enclosing box: a menu or banner that the page
  // never closed properly must not hide the whole <main> or <article>.
  entry.junk = (!story && inJunk()) || indexOf(kJunkTags, name) >= 0 || hasJunkAttributes(tag_);
  stack_.push_back(entry);
}

void ArticlePageExtractor::startParagraph() {
  if (inJunk()) return;
  capturing_ = true;
  captureLevel_ = currentLevel();
  paragraph_.clear();
}

void ArticlePageExtractor::endParagraph() {
  if (!capturing_) return;
  capturing_ = false;
  auto& kept = kept_[captureLevel_];
  size_t& chars = chars_[captureLevel_];
  for (auto& text : htmlToParagraphs(paragraph_)) {
    if (chars >= budget_) break;
    if (text.size() < kMinParagraphChars || isCredit(text)) continue;
    chars += text.size();
    kept.push_back(std::move(text));
  }
  paragraph_.clear();
}

std::vector<std::string> ArticlePageExtractor::takeParagraphs() {
  endParagraph();
  for (int level = ARTICLE; level >= PAGE; --level) {
    if (chars_[level] < kMinStoryChars) continue;
    auto& kept = kept_[level];
    if (!kept.empty() && kept.front().size() <= kMaxHeadlineChars && !endsSentence(kept.front())) {
      kept.erase(kept.begin());
    }
    return std::move(kept);
  }
  return {};
}

}  // namespace news
