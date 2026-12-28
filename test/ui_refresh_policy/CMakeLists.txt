add_executable(UiRefreshPolicyTest
  UiRefreshPolicyTest.cpp
)

target_include_directories(UiRefreshPolicyTest PRIVATE
  ${REPO_ROOT}/src/util
)

target_link_libraries(UiRefreshPolicyTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(UiRefreshPolicyTest)
