#include "NewsArticleBuilder.h"

#include <utility>

#include "NewsText.h"

namespace news {
namespace {

// Keyword matching scans this much of a story; long full-text feeds stay cheap.
constexpr size_t MATCH_SCAN_LIMIT = 24 * 1024;

std::string joinLine(const std::vector<std::string>& parts) {
  std::string out;
  for (const auto& part : parts) {
    if (!out.empty()) out += ' ';
    out += part;
  }
  return out;
}

}  // namespace

bool buildArticle(NewsItem& item, const ArticleOptions& options, NewsArticle& out) {
  std::string title = joinLine(htmlToParagraphs(item.title));
  if (title.empty()) return false;

  const bool contentFirst = item.content.size() >= item.summary.size();
  std::vector<std::string> paragraphs = htmlToParagraphs(contentFirst ? item.content : item.summary);
  if (paragraphs.empty()) paragraphs = htmlToParagraphs(contentFirst ? item.summary : item.content);
  // content:encoded can be a whole article; release it before summarizing.
  std::string().swap(item.content);
  std::string().swap(item.summary);

  // Some feeds repeat the headline as the first line of the text.
  if (!paragraphs.empty() && foldForMatch(paragraphs.front()) == foldForMatch(title)) {
    paragraphs.erase(paragraphs.begin());
  }

  if (!options.foldedKeywords.empty()) {
    std::string haystack = title;
    for (const auto& paragraph : paragraphs) {
      if (haystack.size() >= MATCH_SCAN_LIMIT) break;
      haystack += ' ';
      haystack += paragraph;
    }
    if (!matchesKeywords(options.foldedKeywords, foldForMatch(haystack))) return false;
  }

  out.title = std::move(title);
  out.meta = formatFeedDate(item.date);
  const std::string author = joinLine(htmlToParagraphs(item.author));
  if (!author.empty()) {
    if (!out.meta.empty()) out.meta += " \xC2\xB7 ";
    out.meta += author;
  }
  out.paragraphs = summarize(paragraphs, options.targetChars, options.maxChars);
  return true;
}

}  // namespace news
