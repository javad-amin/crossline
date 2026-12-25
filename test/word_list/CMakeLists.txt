# Same declaration as lib/BlePageTurner/test, so the first one wins either way:
# ArduinoJson 7.4.2 as pinned in platformio.ini, headers only.
FetchContent_Declare(arduinojson GIT_REPOSITORY https://github.com/bblanchon/ArduinoJson.git GIT_TAG v7.4.2
                     SOURCE_SUBDIR no-build)
FetchContent_MakeAvailable(arduinojson)

add_executable(WordListTest WordListTest.cpp ${REPO_ROOT}/src/vocabulary/WordList.cpp)
target_include_directories(WordListTest PRIVATE ../library_builder/stubs ${REPO_ROOT}/src)
target_include_directories(WordListTest SYSTEM PRIVATE ${arduinojson_SOURCE_DIR}/src)
target_link_libraries(WordListTest PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(WordListTest)
