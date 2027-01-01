# ── Settings ─────────────────────────────────────────────────────────────────
enable_language(CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: gnuc_test
# Alias: gnuc::gnuc_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               gnuc::gnuc_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(gnuc_test)

# Target alias
add_executable(gnuc::gnuc_test
    ALIAS gnuc_test
)

# Target sources
target_sources(gnuc_test
    PRIVATE
        ${PROJECT_SOURCE_DIR}/src/gnuc.c
        ${CMAKE_CURRENT_SOURCE_DIR}/gnuc_test.cpp
)

# Target dependencies
target_link_libraries(gnuc_test
    PRIVATE
        gnuc::gnuc_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(gnuc_test
    DISCOVERY_MODE PRE_TEST
)
