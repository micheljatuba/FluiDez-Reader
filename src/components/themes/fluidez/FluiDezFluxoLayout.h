#pragma once

#include <algorithm>

// Vertical budget of the Fluxo Home. Buttons can select every recent book, so
// every "Up next" row has to be on screen: when the rows run out of room the
// gaps tighten first, then the lead title loses lines (it ends in an ellipsis).
namespace FluiDezFluxoLayout {

inline constexpr int kMinRowH = 40;
inline constexpr int kMaxRowH = 46;

struct Request {
  int height = 0;  // left for the lead title, the gaps and the rows
  int titleLineH = 0;
  int titleLines = 1;  // lines the whole title needs
  int rows = 0;        // "Up next" books
  bool news = false;
  bool week = false;
};

struct Fit {
  int titleLines = 1;
  int newsGap = 20;  // above the News row
  int listGap = 26;  // above the "Up next" label
  int weekGap = 18;  // between the last row and the week strip
  int rowH = 0;
};

constexpr Fit fit(const Request& request) {
  Fit result;
  result.titleLines = std::max(1, request.titleLines);
  if (request.rows <= 0) return result;

  const auto rowSpace = [&request, &result] {
    return request.height - result.titleLines * request.titleLineH - (request.news ? result.newsGap : 0) -
           result.listGap - (request.week ? result.weekGap : 0);
  };
  if (rowSpace() < request.rows * kMinRowH) {
    result.newsGap = 14;
    result.listGap = 16;
    result.weekGap = 12;
  }
  while (result.titleLines > 1 && rowSpace() < request.rows * kMinRowH) --result.titleLines;
  // Shorter rows are still better than a book that cannot be seen.
  result.rowH = std::clamp(rowSpace() / request.rows, 0, kMaxRowH);
  return result;
}

}  // namespace FluiDezFluxoLayout
