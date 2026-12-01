#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace news {

// Minimal ZIP writer for EPUB: every entry is stored (no compression), which
// keeps the code small and needs no deflate buffers. Bytes go straight to the
// sink, so only the central directory (a few dozen bytes per entry) stays in
// memory until finish().
class StoredZipWriter {
 public:
  using Sink = std::function<bool(const uint8_t* data, size_t length)>;

  explicit StoredZipWriter(Sink sink, uint16_t dosDate = 0x5B81 /* 2025-12-01 */, uint16_t dosTime = 0);

  bool add(const std::string& name, std::string_view data);
  bool finish();
  bool ok() const { return ok_; }

  static uint32_t crc32(std::string_view data);
  static uint16_t dosDateFor(int year, int month, int day);

 private:
  struct Entry {
    std::string name;
    uint32_t crc;
    uint32_t size;
    uint32_t offset;
  };

  bool emit(const void* data, size_t length);
  bool emit16(uint16_t value);
  bool emit32(uint32_t value);

  Sink sink_;
  std::vector<Entry> entries_;
  uint32_t offset_ = 0;
  uint16_t dosDate_;
  uint16_t dosTime_;
  bool ok_ = true;
  bool finished_ = false;
};

struct NewsArticle {
  std::string title;
  std::string meta;    // "29/11/2026 10:00 · Author"
  std::string source;  // Host name shown under the text.
  std::vector<std::string> paragraphs;
};

struct NewsSection {
  std::string title;
  std::vector<NewsArticle> articles;
};

// Builds a news edition EPUB (EPUB 3 with an EPUB 2 NCX for older readers).
// Every story is its own spine item and table-of-contents entry, so the
// reader's chapter tools (contents list, chapter skip, footer title) move
// between stories. The front page links each source to its headline index
// (sNN.xhtml); each story (sNN-MM.xhtml) links back to that index and on to
// the next story, under the headline and after the text.
//
// Spine order: front, s01, s01-01, s01-02, ..., s02, s02-01, ...
class NewsEpubBuilder {
 public:
  struct Info {
    std::string title;             // "Notícias de 29/11/2026"
    std::string identifier;        // Unique per edition.
    std::string language;          // BCP 47, e.g. "pt-BR".
    std::string dateLabel;         // Shown on the front page; may be empty.
    std::string modified;          // ISO 8601 UTC for dcterms:modified, e.g. "2026-11-29T10:15:00Z".
    std::string contentsLabel;     // Front page heading over the source list.
    std::string unavailableLabel;  // Front page heading over sources that failed.
    std::string backToIndexLabel;  // Story link to its source's headline index.
    std::string nextStoryLabel;    // Story link to the next story of the source.
    std::string backToFrontLabel;  // Index link to the front page.
  };

  NewsEpubBuilder(StoredZipWriter& zip, Info info);

  // Writes the fixed package files. Call once before adding sections.
  bool begin();
  // Writes one source's headline index and its stories. Sections without
  // articles are skipped.
  bool addSection(const NewsSection& section);
  // Lists a source that could not be updated on the front page.
  void addUnavailable(std::string name) { unavailable_.push_back(std::move(name)); }
  // Writes the front page, the package document and the tables of contents,
  // then closes the ZIP.
  bool finish();

  size_t articleCount() const { return articleCount_; }

  // File names inside OEBPS/ (0-based indexes): "s01.xhtml", "s01-02.xhtml".
  static std::string sourceFile(size_t sourceIndex);
  static std::string storyFile(size_t sourceIndex, size_t storyIndex);

  // Exposed for tests.
  static std::string sourceIndexXhtml(const NewsSection& section, size_t sourceIndex, const Info& info);
  static std::string storyXhtml(const NewsSection& section, size_t sourceIndex, size_t storyIndex, const Info& info);

 private:
  struct SectionToc {
    std::string title;
    std::vector<std::string> articleTitles;
  };

  std::string frontPageXhtml() const;
  std::string packageDocument() const;
  std::string navDocument() const;
  std::string ncxDocument() const;

  StoredZipWriter& zip_;
  Info info_;
  std::vector<SectionToc> toc_;
  std::vector<std::string> unavailable_;
  size_t articleCount_ = 0;
};

}  // namespace news
