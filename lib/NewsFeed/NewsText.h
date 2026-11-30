#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Text helpers for the News edition: turn feed HTML into readable paragraphs,
// summarize long articles at sentence boundaries, and match topic keywords
// regardless of case and Portuguese accents.
namespace news {

// Converts an HTML (or plain-text) fragment into paragraphs: tags are removed,
// block tags and <br> start new paragraphs, entities are decoded, whitespace is
// collapsed, scripts/styles are dropped, and feed boilerplate such as
// "The post ... appeared first on ..." is left out.
std::vector<std::string> htmlToParagraphs(std::string_view html);

// Keeps whole paragraphs up to about targetChars. When the text is longer, the
// next paragraph is cut at the last sentence end that fits, never past
// maxChars, so the summary reads naturally instead of stopping mid-sentence.
std::vector<std::string> summarize(const std::vector<std::string>& paragraphs, size_t targetChars, size_t maxChars);

// Lowercases ASCII and removes accents from Latin letters (UTF-8 in and out),
// so "Educação" and "educacao" compare equal.
std::string foldForMatch(std::string_view text);

// Splits a comma, semicolon or newline separated list into folded keywords.
std::vector<std::string> parseKeywords(std::string_view list);

// True when foldedText contains any folded keyword, or when there are none.
bool matchesKeywords(const std::vector<std::string>& foldedKeywords, std::string_view foldedText);

// Formats an RSS (RFC 822) or Atom (ISO 8601) date as "29/11/2026 10:00".
// Returns an empty string when the date cannot be read.
std::string formatFeedDate(std::string_view raw);

// Host part of a URL ("https://www.example.com/a" -> "example.com").
std::string urlHost(std::string_view url);

// Escapes text for XHTML content and attribute values.
std::string escapeXml(std::string_view text);

void appendUtf8(std::string& out, uint32_t codepoint);

// Unicode code point of a Windows-1252 byte (a superset of Latin-1).
uint32_t windows1252ToUnicode(uint8_t byte);

}  // namespace news
