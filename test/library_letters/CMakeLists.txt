add_executable(LibraryLettersTest
  LibraryLettersTest.cpp
  ${REPO_ROOT}/lib/LibraryIndex/LibraryLetters.cpp
  ${REPO_ROOT}/lib/LibraryIndex/LibraryText.cpp
  ${REPO_ROOT}/lib/Utf8/Utf8.cpp
)

target_include_directories(LibraryLettersTest PRIVATE
  ${REPO_ROOT}/lib/LibraryIndex
  ${REPO_ROOT}/lib/Utf8
  ${REPO_ROOT}/src
)

target_link_libraries(LibraryLettersTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(LibraryLettersTest)
