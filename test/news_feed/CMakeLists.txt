find_package(EXPAT REQUIRED)

add_executable(NewsFeedTest
  NewsFeedTest.cpp
  ${REPO_ROOT}/lib/NewsFeed/NewsText.cpp
  ${REPO_ROOT}/lib/NewsFeed/NewsFeedParser.cpp
  ${REPO_ROOT}/lib/NewsFeed/NewsEpubWriter.cpp
  ${REPO_ROOT}/lib/NewsFeed/NewsArticleBuilder.cpp
  ${REPO_ROOT}/lib/NewsFeed/NewsHistory.cpp
  ${REPO_ROOT}/lib/NewsFeed/NewsPageText.cpp
)

target_include_directories(NewsFeedTest PRIVATE
  ${REPO_ROOT}/lib/NewsFeed
  ${REPO_ROOT}/lib/XmlParserUtils
)

target_link_libraries(NewsFeedTest PRIVATE
  EXPAT::EXPAT
  GTest::gtest_main
)

gtest_discover_tests(NewsFeedTest)
