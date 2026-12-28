#include <gtest/gtest.h>

#include "components/themes/fluidez/FluiDezFluxoLayout.h"

namespace {

using FluiDezFluxoLayout::Fit;
using FluiDezFluxoLayout::Request;

int usedHeight(const Request& request, const Fit& fit) {
  return fit.titleLines * request.titleLineH + (request.news ? fit.newsGap : 0) + fit.listGap +
         (request.week ? fit.weekGap : 0) + request.rows * fit.rowH;
}

Request request(const int height, const int titleLines) {
  Request value;
  value.height = height;
  value.titleLineH = 30;
  value.titleLines = titleLines;
  value.rows = 5;
  value.news = true;
  value.week = true;
  return value;
}

}  // namespace

TEST(FluiDezFluxoLayout, KeepsTheUsualSpacingWhenEverythingFits) {
  const Request roomy = request(400, 3);
  const Fit fit = FluiDezFluxoLayout::fit(roomy);
  EXPECT_EQ(fit.titleLines, 3);
  EXPECT_EQ(fit.newsGap, 20);
  EXPECT_EQ(fit.listGap, 26);
  EXPECT_EQ(fit.weekGap, 18);
  EXPECT_LE(fit.rowH, FluiDezFluxoLayout::kMaxRowH);
  EXPECT_GE(fit.rowH, FluiDezFluxoLayout::kMinRowH);
}

TEST(FluiDezFluxoLayout, TightensTheGapsBeforeCuttingTheTitle) {
  // 5 rows of 40, a 2-line title and the usual gaps need 324.
  const Fit fit = FluiDezFluxoLayout::fit(request(310, 2));
  EXPECT_EQ(fit.titleLines, 2);
  EXPECT_LT(fit.listGap, 26);
  EXPECT_GE(fit.rowH, FluiDezFluxoLayout::kMinRowH);
}

TEST(FluiDezFluxoLayout, CutsTheTitleOnlyAsMuchAsNeeded) {
  EXPECT_EQ(FluiDezFluxoLayout::fit(request(310, 3)).titleLines, 2);
  EXPECT_EQ(FluiDezFluxoLayout::fit(request(275, 3)).titleLines, 1);
}

TEST(FluiDezFluxoLayout, NeverUsesMoreThanTheAvailableHeight) {
  for (int height = 80; height <= 500; ++height) {
    for (int lines = 1; lines <= 3; ++lines) {
      const Request space = request(height, lines);
      const Fit fit = FluiDezFluxoLayout::fit(space);
      EXPECT_GE(fit.titleLines, 1);
      EXPECT_GE(fit.rowH, 0);
      if (height >= 272) {
        EXPECT_GE(fit.rowH, FluiDezFluxoLayout::kMinRowH) << height << " with " << lines << " lines";
      }
      EXPECT_LE(usedHeight(space, fit), height) << height << " with " << lines << " lines";
    }
  }
}

TEST(FluiDezFluxoLayout, ASingleBookKeepsItsWholeTitle) {
  Request space = request(60, 3);
  space.rows = 0;
  const Fit fit = FluiDezFluxoLayout::fit(space);
  EXPECT_EQ(fit.titleLines, 3);
  EXPECT_EQ(fit.rowH, 0);
}
