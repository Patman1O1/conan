# ── Settings ─────────────────────────────────────────────────────────────────
enable_language(CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: c_containers_test
# Alias: c_containers::c_containers_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               c_containers::c_containers_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(c_containers_test)

# Target alias
add_executable(c_containers::c_containers_test
    ALIAS c_containers_test
)

# Target sources
target_sources(c_containers_test
    PRIVATE
        ${PROJECT_SOURCE_DIR}/src/c_containers.c
        ${CMAKE_CURRENT_SOURCE_DIR}/c_containers_test.cpp
)

# Target dependencies
target_link_libraries(c_containers_test
    PRIVATE
        c_containers::c_containers_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(c_containers_test
    DISCOVERY_MODE PRE_TEST
)
