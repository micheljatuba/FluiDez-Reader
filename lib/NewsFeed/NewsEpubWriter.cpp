#include "NewsEpubWriter.h"

#include <cstdio>
#include <utility>

#include "NewsText.h"

namespace news {

// ---------------------------------------------------------------------------
// StoredZipWriter

StoredZipWriter::StoredZipWriter(Sink sink, const uint16_t dosDate, const uint16_t dosTime)
    : sink_(std::move(sink)), dosDate_(dosDate), dosTime_(dosTime) {}

uint32_t StoredZipWriter::crc32(std::string_view data) {
  // Nibble-table CRC-32 (IEEE): small table, fast enough for a few hundred KB.
  static constexpr uint32_t kTable[16] = {
      0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
      0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C,
  };
  uint32_t crc = 0xFFFFFFFF;
  for (const char ch : data) {
    const auto byte = static_cast<uint8_t>(ch);
    crc = kTable[(crc ^ byte) & 0x0F] ^ (crc >> 4);
    crc = kTable[(crc ^ (byte >> 4)) & 0x0F] ^ (crc >> 4);
  }
  return crc ^ 0xFFFFFFFF;
}

uint16_t StoredZipWriter::dosDateFor(const int year, const int month, const int day) {
  if (year < 1980 || month < 1 || month > 12 || day < 1 || day > 31) return 0x5B81;
  return static_cast<uint16_t>(((year - 1980) << 9) | (month << 5) | day);
}

bool StoredZipWriter::emit(const void* data, const size_t length) {
  if (!ok_) return false;
  if (length == 0) return true;
  ok_ = sink_(static_cast<const uint8_t*>(data), length);
  if (ok_) offset_ += static_cast<uint32_t>(length);
  return ok_;
}

bool StoredZipWriter::emit16(const uint16_t value) {
  const uint8_t bytes[2] = {static_cast<uint8_t>(value), static_cast<uint8_t>(value >> 8)};
  return emit(bytes, sizeof(bytes));
}

bool StoredZipWriter::emit32(const uint32_t value) {
  const uint8_t bytes[4] = {static_cast<uint8_t>(value), static_cast<uint8_t>(value >> 8),
                            static_cast<uint8_t>(value >> 16), static_cast<uint8_t>(value >> 24)};
  return emit(bytes, sizeof(bytes));
}

bool StoredZipWriter::add(const std::string& name, std::string_view data) {
  if (!ok_ || finished_) return false;
  Entry entry{name, crc32(data), static_cast<uint32_t>(data.size()), offset_};
  emit32(0x04034B50);  // Local file header.
  emit16(20);          // Version needed.
  emit16(0);           // Flags.
  emit16(0);           // Method: stored.
  emit16(dosTime_);
  emit16(dosDate_);
  emit32(entry.crc);
  emit32(entry.size);
  emit32(entry.size);
  emit16(static_cast<uint16_t>(name.size()));
  emit16(0);  // No extra field (EPUB requires none on mimetype).
  emit(name.data(), name.size());
  emit(data.data(), data.size());
  if (ok_) entries_.push_back(std::move(entry));
  return ok_;
}

bool StoredZipWriter::finish() {
  if (!ok_ || finished_) return false;
  finished_ = true;
  const uint32_t directoryOffset = offset_;
  for (const auto& entry : entries_) {
    emit32(0x02014B50);  // Central directory header.
    emit16(20);          // Version made by.
    emit16(20);          // Version needed.
    emit16(0);
    emit16(0);
    emit16(dosTime_);
    emit16(dosDate_);
    emit32(entry.crc);
    emit32(entry.size);
    emit32(entry.size);
    emit16(static_cast<uint16_t>(entry.name.size()));
    emit16(0);  // Extra.
    emit16(0);  // Comment.
    emit16(0);  // Disk.
    emit16(0);  // Internal attributes.
    emit32(0);  // External attributes.
    emit32(entry.offset);
    emit(entry.name.data(), entry.name.size());
  }
  const uint32_t directorySize = offset_ - directoryOffset;
  emit32(0x06054B50);  // End of central directory.
  emit16(0);
  emit16(0);
  emit16(static_cast<uint16_t>(entries_.size()));
  emit16(static_cast<uint16_t>(entries_.size()));
  emit32(directorySize);
  emit32(directoryOffset);
  emit16(0);
  return ok_;
}

// ---------------------------------------------------------------------------
// NewsEpubBuilder

namespace {

constexpr char kStyle[] =
    "body{margin:0 4%;}h1{font-size:1.4em;margin:0.6em 0 0.4em;text-align:left;}"
    "h2{font-size:1.1em;margin:1.2em 0 0.2em;text-align:left;}p{text-indent:0;margin:0.5em 0;text-align:justify;}"
    "p.headline{font-size:1.1em;margin:1em 0 0.2em;text-align:left;}"
    "p.meta{font-size:0.85em;font-style:italic;margin:0 0 0.6em;text-align:left;}"
    "p.source{font-size:0.8em;text-align:right;margin:0.4em 0 0;}"
    "hr{margin:1.2em 0;}ul{padding-left:1.2em;}li{margin:0.5em 0;text-align:left;}"
    "p.nav{font-size:0.9em;text-align:left;margin:1em 0 0;}";

std::string articleAnchor(const size_t index) { return "a" + std::to_string(index + 1); }

// Every story, the first included, is its own anchor: the chapter's first page
// holds the source's headline index.
std::string articleHref(const std::string& file, const size_t index) { return file + "#" + articleAnchor(index); }

void appendLink(std::string& out, const std::string& href, const std::string& label) {
  out += "<a href=\"";
  out += href;
  out += "\">";
  out += escapeXml(label);
  out += "</a>";
}

std::string chapterFile(const size_t index) {
  char name[24];
  std::snprintf(name, sizeof(name), "chapter%02u.xhtml", static_cast<unsigned>(index + 1));
  return name;
}

void appendHead(std::string& out, const std::string& title, const std::string& language) {
  out += "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<!DOCTYPE html>\n";
  out += "<html xmlns=\"http://www.w3.org/1999/xhtml\" xmlns:epub=\"http://www.idpf.org/2007/ops\" lang=\"";
  out += escapeXml(language);
  out += "\" xml:lang=\"";
  out += escapeXml(language);
  out += "\">\n<head><meta charset=\"utf-8\"/><title>";
  out += escapeXml(title);
  out += "</title><style>";
  out += kStyle;
  out += "</style></head>\n<body>\n";
}

}  // namespace

NewsEpubBuilder::NewsEpubBuilder(StoredZipWriter& zip, Info info) : zip_(zip), info_(std::move(info)) {}

bool NewsEpubBuilder::begin() {
  // The mimetype entry must come first and stay uncompressed.
  if (!zip_.add("mimetype", "application/epub+zip")) return false;
  return zip_.add("META-INF/container.xml",
                  "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                  "<container version=\"1.0\" xmlns=\"urn:oasis:names:tc:opendocument:xmlns:container\">\n"
                  "<rootfiles><rootfile full-path=\"OEBPS/content.opf\" "
                  "media-type=\"application/oebps-package+xml\"/></rootfiles>\n</container>\n");
}

std::string NewsEpubBuilder::chapterXhtml(const NewsSection& section, const size_t chapterIndex, const Info& info) {
  const std::string file = chapterFile(chapterIndex);
  std::string out;
  size_t estimate = 1024;
  for (const auto& article : section.articles) {
    estimate += article.title.size() * 2 + article.meta.size() + info.backToIndexLabel.size() +
                info.backToFrontLabel.size() + 200;
    for (const auto& p : article.paragraphs) estimate += p.size() + 16;
  }
  out.reserve(estimate);
  appendHead(out, section.title, info.language);
  out += "<h1>";
  out += escapeXml(section.title);
  out += "</h1>\n<ul class=\"index\">\n";
  for (size_t i = 0; i < section.articles.size(); ++i) {
    out += "<li>";
    appendLink(out, "#" + articleAnchor(i), section.articles[i].title);
    out += "</li>\n";
  }
  out += "</ul>\n";
  if (!info.backToFrontLabel.empty()) {
    out += "<p class=\"nav\">";
    appendLink(out, "front.xhtml", info.backToFrontLabel);
    out += "</p>\n";
  }
  for (size_t i = 0; i < section.articles.size(); ++i) {
    const auto& article = section.articles[i];
    // The story anchor starts its page, so a link back to the index placed on
    // it is the first line the reader sees.
    if (!info.storyBackLabel.empty()) {
      out += "<p class=\"nav\" id=\"";
      out += articleAnchor(i);
      out += "\">";
      appendLink(out, file, info.storyBackLabel);
      out += "</p>\n<p class=\"headline\"><b>";
    } else {
      // Headlines are bold paragraphs: readers draw headings centered and
      // large by default, which would fill half a page per story.
      out += "<p class=\"headline\" id=\"";
      out += articleAnchor(i);
      out += "\"><b>";
    }
    out += escapeXml(article.title);
    out += "</b></p>\n";
    if (!article.meta.empty()) {
      out += "<p class=\"meta\"><i>";
      out += escapeXml(article.meta);
      out += "</i></p>\n";
    }
    for (const auto& paragraph : article.paragraphs) {
      out += "<p>";
      out += escapeXml(paragraph);
      out += "</p>\n";
    }
    if (!article.source.empty()) {
      out += "<p class=\"source\">";
      out += escapeXml(article.source);
      out += "</p>\n";
    }
    if (!info.backToIndexLabel.empty() || !info.backToFrontLabel.empty()) {
      out += "<p class=\"nav\">";
      if (!info.backToIndexLabel.empty()) appendLink(out, file, info.backToIndexLabel);
      if (!info.backToIndexLabel.empty() && !info.backToFrontLabel.empty()) out += " \xC2\xB7 ";
      if (!info.backToFrontLabel.empty()) appendLink(out, "front.xhtml", info.backToFrontLabel);
      out += "</p>\n";
    }
  }
  out += "</body>\n</html>\n";
  return out;
}

bool NewsEpubBuilder::addSection(const NewsSection& section) {
  if (section.articles.empty()) return true;
  SectionToc toc{section.title, chapterFile(toc_.size()), {}};
  toc.articleTitles.reserve(section.articles.size());
  for (const auto& article : section.articles) toc.articleTitles.push_back(article.title);
  if (!zip_.add("OEBPS/" + toc.file, chapterXhtml(section, toc_.size(), info_))) return false;
  articleCount_ += section.articles.size();
  toc_.push_back(std::move(toc));
  return true;
}

std::string NewsEpubBuilder::frontPageXhtml() const {
  std::string out;
  appendHead(out, info_.title, info_.language);
  out += "<h1>";
  out += escapeXml(info_.title);
  out += "</h1>\n";
  if (!info_.dateLabel.empty()) {
    out += "<p class=\"meta\">";
    out += escapeXml(info_.dateLabel);
    out += "</p>\n";
  }
  if (!info_.contentsLabel.empty()) {
    out += "<h2>";
    out += escapeXml(info_.contentsLabel);
    out += "</h2>\n";
  }
  out += "<ul>\n";
  for (const auto& section : toc_) {
    char count[16];
    std::snprintf(count, sizeof(count), " (%u)", static_cast<unsigned>(section.articleTitles.size()));
    out += "<li>";
    appendLink(out, section.file, section.title);
    out += count;
    out += "</li>\n";
  }
  out += "</ul>\n";
  if (!unavailable_.empty()) {
    out += "<h2>";
    out += escapeXml(info_.unavailableLabel);
    out += "</h2>\n<ul>\n";
    for (const auto& name : unavailable_) {
      out += "<li>";
      out += escapeXml(name);
      out += "</li>\n";
    }
    out += "</ul>\n";
  }
  out += "</body>\n</html>\n";
  return out;
}

std::string NewsEpubBuilder::packageDocument() const {
  std::string out;
  out += "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n";
  out += "<package xmlns=\"http://www.idpf.org/2007/opf\" version=\"3.0\" unique-identifier=\"bookid\">\n";
  out += "<metadata xmlns:dc=\"http://purl.org/dc/elements/1.1/\">\n";
  out += "<dc:identifier id=\"bookid\">" + escapeXml(info_.identifier) + "</dc:identifier>\n";
  out += "<dc:title>" + escapeXml(info_.title) + "</dc:title>\n";
  out += "<dc:language>" + escapeXml(info_.language) + "</dc:language>\n";
  out += "<dc:creator>FluiDez Reader</dc:creator>\n";
  out += "<meta property=\"dcterms:modified\">" + escapeXml(info_.modified) + "</meta>\n";
  out += "</metadata>\n<manifest>\n";
  out += "<item id=\"nav\" href=\"nav.xhtml\" media-type=\"application/xhtml+xml\" properties=\"nav\"/>\n";
  out += "<item id=\"ncx\" href=\"toc.ncx\" media-type=\"application/x-dtbncx+xml\"/>\n";
  out += "<item id=\"front\" href=\"front.xhtml\" media-type=\"application/xhtml+xml\"/>\n";
  for (size_t i = 0; i < toc_.size(); ++i) {
    out += "<item id=\"c" + std::to_string(i + 1) + "\" href=\"" + toc_[i].file +
           "\" media-type=\"application/xhtml+xml\"/>\n";
  }
  out += "</manifest>\n<spine toc=\"ncx\">\n<itemref idref=\"front\"/>\n";
  for (size_t i = 0; i < toc_.size(); ++i) out += "<itemref idref=\"c" + std::to_string(i + 1) + "\"/>\n";
  out += "</spine>\n</package>\n";
  return out;
}

std::string NewsEpubBuilder::navDocument() const {
  std::string out;
  appendHead(out, info_.title, info_.language);
  out += "<nav epub:type=\"toc\" id=\"toc\"><ol>\n";
  out += "<li><a href=\"front.xhtml\">" + escapeXml(info_.title) + "</a></li>\n";
  for (const auto& section : toc_) {
    out += "<li><a href=\"" + section.file + "\">" + escapeXml(section.title) + "</a><ol>\n";
    for (size_t i = 0; i < section.articleTitles.size(); ++i) {
      out +=
          "<li><a href=\"" + articleHref(section.file, i) + "\">" + escapeXml(section.articleTitles[i]) + "</a></li>\n";
    }
    out += "</ol></li>\n";
  }
  out += "</ol></nav>\n</body>\n</html>\n";
  return out;
}

std::string NewsEpubBuilder::ncxDocument() const {
  std::string out;
  out += "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n";
  out += "<ncx xmlns=\"http://www.daisy.org/z3986/2005/ncx/\" version=\"2005-1\">\n";
  out += "<head><meta name=\"dtb:uid\" content=\"" + escapeXml(info_.identifier) + "\"/></head>\n";
  out += "<docTitle><text>" + escapeXml(info_.title) + "</text></docTitle>\n<navMap>\n";
  unsigned order = 1;
  out += "<navPoint id=\"front\" playOrder=\"" + std::to_string(order++) + "\"><navLabel><text>" +
         escapeXml(info_.title) + "</text></navLabel><content src=\"front.xhtml\"/></navPoint>\n";
  for (size_t s = 0; s < toc_.size(); ++s) {
    const auto& section = toc_[s];
    out += "<navPoint id=\"s" + std::to_string(s + 1) + "\" playOrder=\"" + std::to_string(order++) +
           "\"><navLabel><text>" + escapeXml(section.title) + "</text></navLabel><content src=\"" + section.file +
           "\"/>\n";
    for (size_t i = 0; i < section.articleTitles.size(); ++i) {
      out += "<navPoint id=\"s" + std::to_string(s + 1) + "a" + std::to_string(i + 1) + "\" playOrder=\"" +
             std::to_string(order++) + "\"><navLabel><text>" + escapeXml(section.articleTitles[i]) +
             "</text></navLabel><content src=\"" + articleHref(section.file, i) + "\"/></navPoint>\n";
    }
    out += "</navPoint>\n";
  }
  out += "</navMap>\n</ncx>\n";
  return out;
}

bool NewsEpubBuilder::finish() {
  return zip_.add("OEBPS/front.xhtml", frontPageXhtml()) && zip_.add("OEBPS/nav.xhtml", navDocument()) &&
         zip_.add("OEBPS/toc.ncx", ncxDocument()) && zip_.add("OEBPS/content.opf", packageDocument()) && zip_.finish();
}

}  // namespace news
