#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "NewsEpubWriter.h"
#include "NewsFeedParser.h"

namespace news {

struct ArticleOptions {
  std::vector<std::string> foldedKeywords;  // From parseKeywords(); empty keeps every story.
  size_t targetChars = 2400;                // Summary length to aim for.
  size_t maxChars = 3600;                   // Hard limit for the summary.
};

// Turns one feed item into an article: plain-text title, date and author
// line, and a summary of whole paragraphs from the richer of the item's
// content and description. Frees the item's raw HTML as it goes. Returns
// false when the item has no title or does not mention any keyword.
// The caller fills NewsArticle::source.
bool buildArticle(NewsItem& item, const ArticleOptions& options, NewsArticle& out);

}  // namespace news
