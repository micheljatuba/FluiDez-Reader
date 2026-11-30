#include "NewsText.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <iterator>

namespace news {
namespace {

struct NamedEntity {
  const char* name;
  uint16_t codepoint;
};

// HTML entities that feeds commonly escape, including every Latin-1 letter
// used in Portuguese and Spanish text.
constexpr NamedEntity kEntities[] = {
    {"amp", '&'},       {"lt", '<'},        {"gt", '>'},        {"quot", '"'},      {"apos", '\''},
    {"nbsp", 0x00A0},   {"copy", 0x00A9},   {"reg", 0x00AE},    {"trade", 0x2122},  {"hellip", 0x2026},
    {"ndash", 0x2013},  {"mdash", 0x2014},  {"lsquo", 0x2018},  {"rsquo", 0x2019},  {"sbquo", 0x201A},
    {"ldquo", 0x201C},  {"rdquo", 0x201D},  {"bdquo", 0x201E},  {"laquo", 0x00AB},  {"raquo", 0x00BB},
    {"bull", 0x2022},   {"middot", 0x00B7}, {"deg", 0x00B0},    {"ordf", 0x00AA},   {"ordm", 0x00BA},
    {"euro", 0x20AC},   {"pound", 0x00A3},  {"cent", 0x00A2},   {"sect", 0x00A7},   {"para", 0x00B6},
    {"times", 0x00D7},  {"divide", 0x00F7}, {"frac12", 0x00BD}, {"frac14", 0x00BC}, {"frac34", 0x00BE},
    {"iexcl", 0x00A1},  {"iquest", 0x00BF}, {"shy", 0x00AD},    {"thinsp", 0x2009}, {"ensp", 0x2002},
    {"emsp", 0x2003},   {"Agrave", 0x00C0}, {"Aacute", 0x00C1}, {"Acirc", 0x00C2},  {"Atilde", 0x00C3},
    {"Auml", 0x00C4},   {"Aring", 0x00C5},  {"AElig", 0x00C6},  {"Ccedil", 0x00C7}, {"Egrave", 0x00C8},
    {"Eacute", 0x00C9}, {"Ecirc", 0x00CA},  {"Euml", 0x00CB},   {"Igrave", 0x00CC}, {"Iacute", 0x00CD},
    {"Icirc", 0x00CE},  {"Iuml", 0x00CF},   {"Ntilde", 0x00D1}, {"Ograve", 0x00D2}, {"Oacute", 0x00D3},
    {"Ocirc", 0x00D4},  {"Otilde", 0x00D5}, {"Ouml", 0x00D6},   {"Oslash", 0x00D8}, {"Ugrave", 0x00D9},
    {"Uacute", 0x00DA}, {"Ucirc", 0x00DB},  {"Uuml", 0x00DC},   {"Yacute", 0x00DD}, {"szlig", 0x00DF},
    {"agrave", 0x00E0}, {"aacute", 0x00E1}, {"acirc", 0x00E2},  {"atilde", 0x00E3}, {"auml", 0x00E4},
    {"aring", 0x00E5},  {"aelig", 0x00E6},  {"ccedil", 0x00E7}, {"egrave", 0x00E8}, {"eacute", 0x00E9},
    {"ecirc", 0x00EA},  {"euml", 0x00EB},   {"igrave", 0x00EC}, {"iacute", 0x00ED}, {"icirc", 0x00EE},
    {"iuml", 0x00EF},   {"ntilde", 0x00F1}, {"ograve", 0x00F2}, {"oacute", 0x00F3}, {"ocirc", 0x00F4},
    {"otilde", 0x00F5}, {"ouml", 0x00F6},   {"oslash", 0x00F8}, {"ugrave", 0x00F9}, {"uacute", 0x00FA},
    {"ucirc", 0x00FB},  {"uuml", 0x00FC},   {"yacute", 0x00FD}, {"yuml", 0x00FF},
};

// Tags whose text is never article prose: code, embeds, photo captions and
// "related stories" boxes.
constexpr const char* kSkippedTags[] = {"script", "style",  "noscript",   "iframe", "svg", "head",
                                        "select", "button", "figcaption", "aside",  "nav"};

// Tags that end the current paragraph.
constexpr const char* kBlockTags[] = {"p",       "div",        "br",         "li",     "ul",   "ol", "h1", "h2",
                                      "h3",      "h4",         "h5",         "h6",     "tr",   "td", "th", "pre",
                                      "section", "article",    "header",     "footer", "hr",   "dl", "dt", "dd",
                                      "table",   "blockquote", "figcaption", "figure", "aside"};

// Paragraphs made only of feed boilerplate ("Read more", WordPress footers).
constexpr const char* kBoilerplate[] = {"appeared first on", "apareceu primeiro em", "leia mais",
                                        "continue lendo",    "continue reading",     "read more",
                                        "saiba mais"};

// Short paragraphs starting like this are promos and widget leftovers, not
// part of the story ("VÍDEOS: ...", "Veja também: ...", embed placeholders).
constexpr const char* kBoilerplatePrefixes[] = {
    "videos:", "video:", "veja tambem", "leia tambem", "veja mais", "veja outras", "assista", "publicidade",
    "initial plugin text", "see also", "related:", "watch:", "advertisement", "agora no g1",
    // Photo credits left on their own line.
    "reproducao/", "reproducao:", "divulgacao/", "divulgacao:", "foto:", "fotos:", "foto/",
    "imagem:", "credito:", "photo:", "image:"};

bool isSpaceByte(const char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }

bool listContains(const char* const* list, const size_t count, const std::string& name) {
  for (size_t i = 0; i < count; ++i) {
    if (name == list[i]) return true;
  }
  return false;
}

// Decodes an entity starting at text[pos] == '&'. On success appends the
// character, advances pos past ';' and returns true.
bool decodeEntity(std::string_view text, size_t& pos, std::string& out) {
  const size_t semicolon = text.find(';', pos + 1);
  if (semicolon == std::string_view::npos || semicolon - pos > 10) return false;
  const std::string_view body = text.substr(pos + 1, semicolon - pos - 1);
  if (body.empty()) return false;
  uint32_t codepoint = 0;
  if (body[0] == '#') {
    const bool hex = body.size() > 1 && (body[1] == 'x' || body[1] == 'X');
    const size_t start = hex ? 2 : 1;
    if (start >= body.size()) return false;
    for (size_t i = start; i < body.size(); ++i) {
      const char c = body[i];
      uint32_t digit = 0;
      if (c >= '0' && c <= '9') {
        digit = static_cast<uint32_t>(c - '0');
      } else if (hex && c >= 'a' && c <= 'f') {
        digit = static_cast<uint32_t>(c - 'a' + 10);
      } else if (hex && c >= 'A' && c <= 'F') {
        digit = static_cast<uint32_t>(c - 'A' + 10);
      } else {
        return false;
      }
      codepoint = codepoint * (hex ? 16u : 10u) + digit;
      if (codepoint > 0x10FFFF) return false;
    }
  } else {
    const auto* found =
        std::find_if(std::begin(kEntities), std::end(kEntities), [&](const NamedEntity& e) { return body == e.name; });
    if (found == std::end(kEntities)) return false;
    codepoint = found->codepoint;
  }
  if (codepoint == 0) return false;
  appendUtf8(out, codepoint);
  pos = semicolon + 1;
  return true;
}

// Appends text to the current paragraph, collapsing runs of whitespace
// (including no-break spaces) into one space.
void appendText(std::string& paragraph, std::string_view text) {
  for (size_t i = 0; i < text.size(); ++i) {
    const char c = text[i];
    const bool nbsp =
        static_cast<unsigned char>(c) == 0xC2 && i + 1 < text.size() && static_cast<unsigned char>(text[i + 1]) == 0xA0;
    if (isSpaceByte(c) || nbsp) {
      if (nbsp) ++i;
      if (!paragraph.empty() && paragraph.back() != ' ') paragraph.push_back(' ');
      continue;
    }
    paragraph.push_back(c);
  }
}

void trim(std::string& s) {
  size_t start = 0;
  while (start < s.size() && isSpaceByte(s[start])) ++start;
  size_t end = s.size();
  while (end > start && isSpaceByte(s[end - 1])) --end;
  s = s.substr(start, end - start);
}

bool isBoilerplate(const std::string& paragraph) {
  if (paragraph.size() > 240) return false;
  // A leading emoji or pictograph marks a promo line ("📱 Veja outras
  // notícias ...", "✅ Siga o canal ..."): U+1F000 and up, or U+2190..U+2BFF.
  const auto lead = static_cast<unsigned char>(paragraph[0]);
  if (lead == 0xF0) return true;
  if (lead == 0xE2 && paragraph.size() > 1) {
    const auto second = static_cast<unsigned char>(paragraph[1]);
    if (second >= 0x86 && second <= 0xAF) return true;
  }
  const std::string folded = foldForMatch(paragraph);
  for (const char* phrase : kBoilerplate) {
    if (folded.find(phrase) != std::string::npos) return true;
  }
  for (const char* prefix : kBoilerplatePrefixes) {
    if (folded.compare(0, strlen(prefix), prefix) == 0) return true;
  }
  return false;
}

// Drops a trailing timestamp in parentheses, e.g. "... (29/11/2026 - 11h33)".
void stripTrailingTimestamp(std::string& paragraph) {
  if (paragraph.empty() || paragraph.back() != ')') return;
  const size_t open = paragraph.rfind('(');
  if (open == std::string::npos || paragraph.size() - open > 26) return;
  bool digits = false;
  for (size_t i = open + 1; i + 1 < paragraph.size(); ++i) {
    const char c = paragraph[i];
    if (c >= '0' && c <= '9') {
      digits = true;
    } else if (c != '/' && c != ' ' && c != '-' && c != ':' && c != 'h' && c != '.') {
      return;
    }
  }
  if (!digits) return;
  paragraph.resize(open);
  trim(paragraph);
}

void finishParagraph(std::string& paragraph, std::vector<std::string>& out) {
  trim(paragraph);
  stripTrailingTimestamp(paragraph);
  if (!paragraph.empty() && !isBoilerplate(paragraph)) out.push_back(std::move(paragraph));
  paragraph.clear();
}

// True for text without paragraph markup, where line breaks are the only
// paragraph boundaries (some feeds send plain text in <description>, at most
// after an <img> and a <br>).
bool isPlainText(std::string_view html) {
  for (size_t pos = html.find('<'); pos != std::string_view::npos; pos = html.find('<', pos + 1)) {
    const size_t start = pos + 1;
    if (start >= html.size()) break;
    const char c = static_cast<char>(html[start] | 0x20);
    const char d = start + 1 < html.size() ? static_cast<char>(html[start + 1] | 0x20) : ' ';
    if ((c == 'p' && !isalpha(static_cast<unsigned char>(d))) || (c == 'd' && d == 'i') || (c == 'l' && d == 'i') ||
        (c == 'h' && d >= '1' && d <= '6')) {
      return false;
    }
  }
  return true;
}

// Reads a tag name starting after '<' (and after '/' for closing tags).
std::string tagName(std::string_view html, size_t pos) {
  std::string name;
  while (pos < html.size() && name.size() < 16) {
    const char c = html[pos];
    if (isSpaceByte(c) || c == '>' || c == '/') break;
    name.push_back(static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c));
    ++pos;
  }
  return name;
}

// End of a tag (index of '>'), skipping quoted attribute values.
size_t tagEnd(std::string_view html, size_t pos) {
  char quote = 0;
  for (; pos < html.size(); ++pos) {
    const char c = html[pos];
    if (quote) {
      if (c == quote) quote = 0;
    } else if (c == '"' || c == '\'') {
      quote = c;
    } else if (c == '>') {
      return pos;
    }
  }
  return std::string_view::npos;
}

bool sentenceEnd(std::string_view text, size_t pos) {
  const char c = text[pos];
  if (c != '.' && c != '!' && c != '?') return false;
  // "..." and "3.5" are not sentence ends.
  if (pos + 1 < text.size() && text[pos + 1] != ' ' && text[pos + 1] != '"') return false;
  return true;
}

// Cuts text to at most limit bytes after the last sentence end that fits.
// Without one (or when it would keep too little), cuts at a word boundary and
// adds an ellipsis if allowWordCut, else returns an empty string. Never
// splits a UTF-8 sequence.
std::string cutText(const std::string& text, size_t limit, const bool allowWordCut) {
  if (text.size() <= limit) return text;
  size_t best = 0;
  for (size_t i = 0; i < limit; ++i) {
    if (sentenceEnd(text, i)) best = i + 1;
  }
  if (best > 0 && (!allowWordCut || best >= limit / 3)) return text.substr(0, best);
  if (!allowWordCut) return {};
  size_t cut = text.rfind(' ', limit);
  if (cut == std::string::npos || cut < limit / 2) {
    cut = limit;
    while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80) --cut;
  }
  std::string out = text.substr(0, cut);
  while (!out.empty() && (out.back() == ' ' || out.back() == ',' || out.back() == ';' || out.back() == ':')) {
    out.pop_back();
  }
  out += "\xE2\x80\xA6";  // …
  return out;
}

// Decodes one UTF-8 sequence at text[i]; advances i. Invalid bytes decode as
// themselves so ASCII-only callers keep working.
uint32_t nextCodepoint(std::string_view text, size_t& i) {
  const auto b0 = static_cast<unsigned char>(text[i++]);
  if (b0 < 0x80) return b0;
  int extra = 0;
  uint32_t cp = 0;
  if ((b0 & 0xE0) == 0xC0) {
    extra = 1;
    cp = b0 & 0x1F;
  } else if ((b0 & 0xF0) == 0xE0) {
    extra = 2;
    cp = b0 & 0x0F;
  } else if ((b0 & 0xF8) == 0xF0) {
    extra = 3;
    cp = b0 & 0x07;
  } else {
    return b0;
  }
  for (int k = 0; k < extra; ++k) {
    if (i >= text.size() || (static_cast<unsigned char>(text[i]) & 0xC0) != 0x80) return 0xFFFD;
    cp = (cp << 6) | (static_cast<unsigned char>(text[i++]) & 0x3F);
  }
  return cp;
}

// Base letter of a Latin-1 accented character, or 0 when there is none.
char baseLetter(uint32_t cp) {
  static constexpr char kLatin1[] =
      // C0..CF
      "AAAAAAACEEEEIIII"
      // D0..DF
      "DNOOOOO\0OUUUUYTs"
      // E0..EF
      "aaaaaaaceeeeiiii"
      // F0..FF
      "dnooooo\0ouuuuyty";
  if (cp < 0xC0 || cp > 0xFF) return 0;
  return kLatin1[cp - 0xC0];
}

int monthFromName(std::string_view name) {
  static constexpr const char* kMonths[] = {"jan", "feb", "mar", "apr", "may", "jun",
                                            "jul", "aug", "sep", "oct", "nov", "dec"};
  if (name.size() < 3) return 0;
  char lower[4] = {0};
  for (int i = 0; i < 3; ++i) {
    const char c = name[i];
    lower[i] = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
  }
  for (int m = 0; m < 12; ++m) {
    if (std::strncmp(lower, kMonths[m], 3) == 0) return m + 1;
  }
  return 0;
}

bool readNumber(std::string_view text, size_t& pos, int digits, int& out) {
  int value = 0;
  int read = 0;
  while (pos < text.size() && read < digits && text[pos] >= '0' && text[pos] <= '9') {
    value = value * 10 + (text[pos] - '0');
    ++pos;
    ++read;
  }
  if (read == 0) return false;
  out = value;
  return true;
}

std::string formatDate(int day, int month, int year, int hour, int minute, bool hasTime) {
  if (day < 1 || day > 31 || month < 1 || month > 12 || year < 1970 || year > 2200) return {};
  char buf[24];
  if (hasTime && hour >= 0 && hour < 24 && minute >= 0 && minute < 60) {
    std::snprintf(buf, sizeof(buf), "%02d/%02d/%04d %02d:%02d", day, month, year, hour, minute);
  } else {
    std::snprintf(buf, sizeof(buf), "%02d/%02d/%04d", day, month, year);
  }
  return buf;
}

}  // namespace

uint32_t windows1252ToUnicode(const uint8_t byte) {
  // Code points for bytes 0x80..0x9F; undefined bytes map to U+FFFD.
  static constexpr uint16_t kHigh[32] = {
      0x20AC, 0xFFFD, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160,
      0x2039, 0x0152, 0xFFFD, 0x017D, 0xFFFD, 0xFFFD, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022,
      0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0xFFFD, 0x017E, 0x0178,
  };
  return byte >= 0x80 && byte < 0xA0 ? kHigh[byte - 0x80] : byte;
}

void appendUtf8(std::string& out, const uint32_t cp) {
  if (cp < 0x80) {
    out.push_back(static_cast<char>(cp));
  } else if (cp < 0x800) {
    out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else if (cp < 0x10000) {
    out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else {
    out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  }
}

std::vector<std::string> htmlToParagraphs(std::string_view html) {
  std::vector<std::string> out;
  std::string paragraph;
  std::string skipping;  // Name of the tag whose content is being skipped.
  std::string decoded;
  const bool plain = isPlainText(html);
  // Where the open <a> started in the paragraph: "Leia mais" links are cut.
  size_t anchorStart = std::string::npos;
  size_t pos = 0;
  while (pos < html.size()) {
    const char c = html[pos];
    if (c == '<') {
      if (html.compare(pos, 4, "<!--") == 0) {
        const size_t end = html.find("-->", pos + 4);
        pos = end == std::string_view::npos ? html.size() : end + 3;
        continue;
      }
      const bool closing = pos + 1 < html.size() && html[pos + 1] == '/';
      const std::string name = tagName(html, pos + (closing ? 2 : 1));
      const size_t end = tagEnd(html, pos + 1);
      if (!name.empty() && end == std::string_view::npos) break;  // Cut off mid-tag (field limit).
      if (name.empty()) {
        // A lone '<' in text: keep it.
        if (skipping.empty()) paragraph.push_back('<');
        ++pos;
        continue;
      }
      pos = end + 1;
      if (!skipping.empty()) {
        if (closing && name == skipping) skipping.clear();
        continue;
      }
      const bool selfClosing = end > 0 && html[end - 1] == '/';
      if (!closing && !selfClosing && listContains(kSkippedTags, std::size(kSkippedTags), name)) {
        skipping = name;
        continue;
      }
      if (name == "a") {
        if (!closing) {
          anchorStart = paragraph.size();
        } else if (anchorStart != std::string::npos && anchorStart <= paragraph.size()) {
          std::string label = paragraph.substr(anchorStart);
          trim(label);
          if (!label.empty() && label.size() <= 40 && isBoilerplate(label)) {
            paragraph.resize(anchorStart);
            trim(paragraph);
          }
          anchorStart = std::string::npos;
        }
        continue;
      }
      if (listContains(kBlockTags, std::size(kBlockTags), name)) {
        finishParagraph(paragraph, out);
        anchorStart = std::string::npos;
      }
      continue;
    }
    if (!skipping.empty()) {
      ++pos;
      continue;
    }
    if (c == '&') {
      decoded.clear();
      if (decodeEntity(html, pos, decoded)) {
        appendText(paragraph, decoded);
        continue;
      }
    }
    if (plain && c == '\n') {
      finishParagraph(paragraph, out);
      ++pos;
      continue;
    }
    // Copy a run of plain text at once.
    const size_t next = html.find_first_of(plain ? "<&\n" : "<&", pos + 1);
    const size_t stop = next == std::string_view::npos ? html.size() : next;
    appendText(paragraph, html.substr(pos, stop - pos));
    pos = stop;
  }
  finishParagraph(paragraph, out);
  return out;
}

namespace {

// True when a paragraph cannot close a summary: it ends with ':' or it is a
// short line without closing punctuation (a subheading or a list label).
bool endsUnfinished(const std::string& paragraph) {
  if (paragraph.empty()) return true;
  const char last = paragraph.back();
  if (last == ':') return true;
  if (paragraph.size() >= 100) return false;
  if (last == '.' || last == '!' || last == '?' || last == ';' || last == '"' || last == '\'' || last == ')') {
    return false;
  }
  // UTF-8 closers: … ” » ’
  const auto endsWith = [&](const char* tail) {
    const size_t n = strlen(tail);
    return paragraph.size() >= n && paragraph.compare(paragraph.size() - n, n, tail) == 0;
  };
  return !(endsWith("\xE2\x80\xA6") || endsWith("\xE2\x80\x9D") || endsWith("\xC2\xBB") || endsWith("\xE2\x80\x99"));
}

}  // namespace

std::vector<std::string> summarize(const std::vector<std::string>& paragraphs, const size_t targetChars,
                                   const size_t maxChars) {
  std::vector<std::string> out;
  size_t total = 0;
  for (const auto& paragraph : paragraphs) {
    if (total + paragraph.size() <= targetChars) {
      out.push_back(paragraph);
      total += paragraph.size();
      continue;
    }
    // Add the whole sentences of the next paragraph that still fit; cut inside
    // a sentence (with an ellipsis) only while the summary is still short.
    const size_t room = maxChars > total ? maxChars - total : 0;
    if (total < targetChars && room > 40) {
      const bool shortSoFar = total < targetChars * 2 / 3;
      std::string partial = cutText(paragraph, std::min(room, targetChars - total + targetChars / 3), shortSoFar);
      if (!partial.empty()) out.push_back(std::move(partial));
    }
    break;
  }
  // Never end on a subheading, a list label or a line introducing a list.
  while (out.size() > 1 && endsUnfinished(out.back())) out.pop_back();
  return out;
}

std::string foldForMatch(std::string_view text) {
  std::string out;
  out.reserve(text.size());
  size_t i = 0;
  while (i < text.size()) {
    const uint32_t cp = nextCodepoint(text, i);
    if (cp < 0x80) {
      out.push_back(static_cast<char>(cp >= 'A' && cp <= 'Z' ? cp - 'A' + 'a' : cp));
      continue;
    }
    const char base = baseLetter(cp);
    if (base) {
      out.push_back(static_cast<char>(base >= 'A' && base <= 'Z' ? base - 'A' + 'a' : base));
    } else {
      appendUtf8(out, cp);
    }
  }
  return out;
}

std::vector<std::string> parseKeywords(std::string_view list) {
  std::vector<std::string> out;
  size_t start = 0;
  while (start <= list.size()) {
    const size_t end = list.find_first_of(",;\n", start);
    const size_t stop = end == std::string_view::npos ? list.size() : end;
    std::string keyword = foldForMatch(list.substr(start, stop - start));
    trim(keyword);
    if (!keyword.empty() && std::find(out.begin(), out.end(), keyword) == out.end()) out.push_back(std::move(keyword));
    if (end == std::string_view::npos) break;
    start = end + 1;
  }
  return out;
}

bool matchesKeywords(const std::vector<std::string>& foldedKeywords, std::string_view foldedText) {
  if (foldedKeywords.empty()) return true;
  return std::any_of(foldedKeywords.begin(), foldedKeywords.end(),
                     [&](const std::string& keyword) { return foldedText.find(keyword) != std::string_view::npos; });
}

std::string formatFeedDate(std::string_view raw) {
  size_t pos = 0;
  while (pos < raw.size() && isSpaceByte(raw[pos])) ++pos;
  if (pos >= raw.size()) return {};
  int year = 0;
  int month = 0;
  int day = 0;
  int hour = -1;
  int minute = -1;
  if (raw[pos] >= '0' && raw[pos] <= '9' && pos + 4 < raw.size() && raw[pos + 4] == '-') {
    // ISO 8601: 2026-11-29T10:00:00-03:00
    if (!readNumber(raw, pos, 4, year) || pos >= raw.size() || raw[pos++] != '-') return {};
    if (!readNumber(raw, pos, 2, month) || pos >= raw.size() || raw[pos++] != '-') return {};
    if (!readNumber(raw, pos, 2, day)) return {};
    if (pos < raw.size() && (raw[pos] == 'T' || raw[pos] == ' ')) {
      ++pos;
      if (readNumber(raw, pos, 2, hour) && pos < raw.size() && raw[pos] == ':') {
        ++pos;
        readNumber(raw, pos, 2, minute);
      }
    }
    return formatDate(day, month, year, hour, minute, minute >= 0);
  }
  // RFC 822: [Sat, ]29 Nov 2026 10:00:00 -0300
  const size_t comma = raw.find(',', pos);
  if (comma != std::string_view::npos && comma - pos <= 10) pos = comma + 1;
  while (pos < raw.size() && raw[pos] == ' ') ++pos;
  if (!readNumber(raw, pos, 2, day)) return {};
  while (pos < raw.size() && raw[pos] == ' ') ++pos;
  month = monthFromName(raw.substr(pos));
  while (pos < raw.size() && raw[pos] != ' ') ++pos;
  while (pos < raw.size() && raw[pos] == ' ') ++pos;
  if (!readNumber(raw, pos, 4, year)) return {};
  if (year < 100) year += 2000;
  while (pos < raw.size() && raw[pos] == ' ') ++pos;
  if (readNumber(raw, pos, 2, hour) && pos < raw.size() && raw[pos] == ':') {
    ++pos;
    readNumber(raw, pos, 2, minute);
  }
  return formatDate(day, month, year, hour, minute, minute >= 0);
}

std::string urlHost(std::string_view url) {
  // Tracking redirects carry the real address after '*' or '=':
  // https://redir.folha.com.br/redir/online/.../*https://www1.folha.uol.com.br/...
  const size_t inner = url.find("http", 8);
  if (inner != std::string_view::npos && (url[inner - 1] == '*' || url[inner - 1] == '=')) url = url.substr(inner);
  size_t start = url.find("://");
  start = start == std::string_view::npos ? 0 : start + 3;
  const size_t end = url.find_first_of("/:?#", start);
  std::string host(url.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));
  // "www.", "www1." ...
  if (host.compare(0, 3, "www") == 0) {
    size_t dot = 3;
    while (dot < host.size() && host[dot] >= '0' && host[dot] <= '9') ++dot;
    if (dot < host.size() && host[dot] == '.') host.erase(0, dot + 1);
  }
  return host;
}

std::string escapeXml(std::string_view text) {
  std::string out;
  out.reserve(text.size() + 16);
  for (const char c : text) {
    switch (c) {
      case '&':
        out += "&amp;";
        break;
      case '<':
        out += "&lt;";
        break;
      case '>':
        out += "&gt;";
        break;
      case '"':
        out += "&quot;";
        break;
      default:
        // XML 1.0 forbids most control characters.
        if (static_cast<unsigned char>(c) >= 0x20 || c == '\t' || c == '\n') out.push_back(c);
        break;
    }
  }
  return out;
}

}  // namespace news
