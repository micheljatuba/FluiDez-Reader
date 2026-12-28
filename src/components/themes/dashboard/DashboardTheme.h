#pragma once

class GfxRenderer;
struct BookReadingStats;
struct GlobalReadingStats;
struct RecentBook;

namespace DashboardMetrics {
constexpr int topPadding = 50;
constexpr int contentHeight = 690;
constexpr int buttonHintsHeight = 40;
constexpr int coverImageWidth = 296;
constexpr int coverImageHeight = 444;
}  // namespace DashboardMetrics

// Dashboard sleep screen. The Home theme it came from was replaced by the
// FluiDez themes.
class DashboardTheme {
 public:
  void drawSleepScreen(const GfxRenderer& renderer, const RecentBook& book, const BookReadingStats* stats,
                       const GlobalReadingStats* globalStats, float progressPercent = -1.0f,
                       const char* currentChapterTitle = nullptr, bool inverted = false) const;
};
