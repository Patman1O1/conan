# ── Settings ─────────────────────────────────────────────────────────────────
enable_language(CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: ctmpl_test
# Alias: ctmpl::ctmpl_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               ctmpl::ctmpl_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(ctmpl_test)

# Target alias
add_executable(ctmpl::ctmpl_test
    ALIAS ctmpl_test
)

# Target sources
target_sources(ctmpl_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/ctmpl_test.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/shared_list.c
)

# Target dependencies
target_link_libraries(ctmpl_test
    PRIVATE
        ctmpl::ctmpl_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(ctmpl_test
    DISCOVERY_MODE PRE_TEST
)
