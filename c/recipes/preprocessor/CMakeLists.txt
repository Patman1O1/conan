# ── Information ──────────────────────────────────────────────────────────────
cmake_minimum_required(VERSION 4.3.0)
project("preprocessor"
        VERSION 0.1.0
        DESCRIPTION ""
        LANGUAGES C
)

# CMake Information
cmake_file_api(
        QUERY
        API_VERSION 1
        CODEMODEL 2.3
)

# ── Settings ─────────────────────────────────────────────────────────────────
if(PROJECT_IS_TOP_LEVEL)
    # C Settings
    set(CMAKE_C_STANDARD 23)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS OFF)
    set(CMAKE_C_VISIBILITY_PRESET hidden)
    set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

    # Link compile_commands.json into .clang/ for clangd. Packaging recipes
    # (e.g. Conan Center) turn this off so the build never writes to sources.
    option(PREPROCESSOR_CLANGD_SYMLINK "Symlink compile_commands.json into .clang/" ON)
    if(PREPROCESSOR_CLANGD_SYMLINK)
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
# Target: preprocessor_headers
# Alias: preprocessor::preprocessor_headers
# Type: Interface Library
# ───────────────────────────────────────────────────────────────────────────── 
# Target definition
add_library(preprocessor_headers INTERFACE)

# Target alias
add_library(preprocessor::preprocessor_headers 
    ALIAS
        preprocessor_headers
)

# Target headers
target_include_directories(preprocessor_headers
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: preprocessor
# Alias: preprocessor::preprocessor
# Type: Interface Library
# Dependencies: preprocessor::preprocessor_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_library(preprocessor INTERFACE)

# Target alias
add_library(preprocessor::preprocessor
    ALIAS
        preprocessor
)

# Target dependencies
target_link_libraries(preprocessor
    INTERFACE
        preprocessor::preprocessor_headers
)

# Target properties
set_target_properties(preprocessor PROPERTIES
        OUTPUT_NAME preprocessor
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
        C_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
)

if(NOT CMAKE_SKIP_INSTALL_RULES)
    # Install preprocessor
    install(TARGETS preprocessor
            RUNTIME COMPONENT preprocessor
            LIBRARY COMPONENT preprocessor
            NAMELINK_COMPONENT preprocessor
            ARCHIVE COMPONENT preprocessor
            INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
endif()

# ── Subdirectories ───────────────────────────────────────────────────────────
if(BUILD_TESTS)
    # Register tests with CTest here, at the top level, so that running
    # `ctest` in the build directory finds them.
    enable_testing()
    add_subdirectory(tests)
endif()
