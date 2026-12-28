add_executable(FluiDezHomeTest
  FluxoLayoutTest.cpp
  ReadingHistoryTest.cpp
  ${REPO_ROOT}/src/activities/reader/ReadingStatsUtils.cpp
)

# The stubs come first: ReadingStatsUtils only needs the clock, two settings
# and the month names from the app.
target_include_directories(FluiDezHomeTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/stubs
  ${REPO_ROOT}/src
  ${REPO_ROOT}/src/activities/reader
)

target_link_libraries(FluiDezHomeTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(FluiDezHomeTest)
