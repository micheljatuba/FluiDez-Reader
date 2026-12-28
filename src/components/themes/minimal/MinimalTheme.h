#pragma once

class GfxRenderer;
struct BookReadingStats;
struct GlobalReadingStats;
struct RecentBook;

namespace MinimalMetrics {
constexpr int topPadding = 50;
constexpr int coverHeight = 583;
constexpr int coverWidth = (coverHeight * 3 + 2) / 5;
constexpr int coverImageWidth = coverWidth;
constexpr int coverImageHeight = 525;
}  // namespace MinimalMetrics

// Minimal and Minimal Stats sleep screens. The Home theme they came from was
// replaced by the FluiDez themes.
class MinimalTheme {
 public:
  void drawSleepScreen(const GfxRenderer& renderer, const RecentBook& book, const BookReadingStats* stats = nullptr,
                       float progressPercent = -1.0f, bool inverted = false) const;
  void drawStatsSleepScreen(const GfxRenderer& renderer, const RecentBook& book, const BookReadingStats* stats,
                            const GlobalReadingStats* globalStats, float progressPercent = -1.0f,
                            bool inverted = false) const;
};
