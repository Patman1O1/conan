# ── Information ──────────────────────────────────────────────────────────────
cmake_minimum_required(VERSION 4.3.0)
project("collections"
        VERSION 0.1.0
        DESCRIPTION ""
        LANGUAGES CXX
)

# CMake Information
cmake_file_api(
        QUERY
        API_VERSION 1
        CODEMODEL 2.3
)

# ── Settings ─────────────────────────────────────────────────────────────────
if(PROJECT_IS_TOP_LEVEL)
    # C++ Settings
    set(CMAKE_CXX_STANDARD 26)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_CXX_VISIBILITY_PRESET hidden)
    set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

    # Link compile_commands.json into .clang/ for clangd. Packaging recipes
    # (e.g. Conan Center) turn this off so the build never writes to sources.
    option(COLLECTIONS_CLANGD_SYMLINK "Symlink compile_commands.json into .clang/" ON)
    if(COLLECTIONS_CLANGD_SYMLINK)
        file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/.clang)
        execute_process(
            COMMAND ${CMAKE_COMMAND} -E create_symlink
                ${CMAKE_CURRENT_BINARY_DIR}/compile_commands.json
                ${CMAKE_CURRENT_SOURCE_DIR}/.clang/compile_commands.json
        )
    endif()

    # Project Settings
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

    # Project Options
    option(BUILD_BENCHMARKS "Build the project's benchmark suite" OFF)
    option(BUILD_TESTS "Build the project's test suite" OFF)

    # Set default build type if not specified
    if(NOT DEFINED CMAKE_BUILD_TYPE AND NOT DEFINED CMAKE_CONFIGURATION_TYPES)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
        set_property(
            CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug"
                                                    "Release"
                                                    "MinSizeRel"
                                                    "RelWithDebInfo"
        )
    endif()
endif()

# ── Dependencies ─────────────────────────────────────────────────────────────
if(BUILD_BENCHMARKS)
    find_package(benchmark REQUIRED)
endif()

if(BUILD_TESTS)
    find_package(GTest REQUIRED)
endif()

include(GNUInstallDirs)

# ── Installation ─────────────────────────────────────────────────────────────
if(NOT CMAKE_SKIP_INSTALL_RULES)
    # Install headers
    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
            TYPE INCLUDE)
endif()

# ─────────────────────────────────────────────────────────────────────────────
# Target: headers
# Alias: collections::headers
# Type: Interface Library
# ───────────────────────────────────────────────────────────────────────────── 
# Target definition
add_library(headers INTERFACE)

# Target alias
add_library(collections::headers ALIAS headers)

# Target headers
target_include_directories(headers
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: collections
# Alias: collections::collections
# Type: Interface Library
# Dependencies: collections::collections_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_library(collections INTERFACE)

# Target alias
add_library(collections::collections
    ALIAS
        collections
)

# Target dependencies
target_link_libraries(collections
    INTERFACE
        collections::headers
)

# Target properties
set_target_properties(collections PROPERTIES
        OUTPUT_NAME collections
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
)

if(NOT CMAKE_SKIP_INSTALL_RULES)
    # Install collections
    install(TARGETS collections
            RUNTIME COMPONENT collections
            LIBRARY COMPONENT collections
            NAMELINK_COMPONENT collections
            ARCHIVE COMPONENT collections
            INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
endif()

# ── Subdirectories ───────────────────────────────────────────────────────────
if(BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

if(BUILD_TESTS)
    # Register tests with CTest here, at the top level, so that running
    # `ctest` in the build directory finds them.
    enable_testing()
    add_subdirectory(tests)
endif()
