# ─────────────────────────────────────────────────────────────────────────────
# Target: memory
# Alias: memory::memory
# Type: Static Library
# Dependencies: memory::memory_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_library(memory STATIC)

# Target alias
add_library(memory::memory ALIAS memory)

# Target sources
target_sources(memory
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/alignment.cpp
)

# Target dependencies
target_link_libraries(memory
    PUBLIC
        memory::memory_headers
)

# Export configuration
include(GenerateExportHeader)

if(BUILD_SHARED_LIBS)
    # Export file name for a shared build
    set(EXPORT_HEADER_FILE export_shared.hpp)

    # Primary target properties
    set_target_properties(memory PROPERTIES
            OUTPUT_NAME memory
            VERSION ${PROJECT_VERSION}
            SOVERSION ${PROJECT_VERSION_MAJOR}
            CXX_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN ON
    )

    # Define compile definitions
    target_compile_definitions(memory
            PUBLIC
                $<$<NOT:$<BOOL:${BUILD_SHARED_LIBS}>>:MEMORY_STATIC_DEFINE>
    )
else()
    # Export file name for a static build
    set(EXPORT_HEADER_FILE export_static.hpp)

    # Primary target properties
    set_target_properties(memory PROPERTIES
            OUTPUT_NAME memory
            VERSION ${PROJECT_VERSION}
            SOVERSION ${PROJECT_VERSION_MAJOR}
            POSITION_INDEPENDENT_CODE ON
    )

    # A static build must see the STATIC_DEFINE guard from the generated export header
    target_compile_definitions(memory
            PUBLIC
                MEMORY_STATIC_DEFINE
    )
endif()

# Generate the export header into the build tree
generate_export_header(memory
        EXPORT_FILE_NAME include/memory/${EXPORT_HEADER_FILE}
)

# Make the generated export header visible to this target and its consumers
target_include_directories(memory
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if(NOT CMAKE_SKIP_INSTALL_RULES)
    include(GNUInstallDirs)

    # Install the library target (Conan/CMakeDeps provides the config + targets files)
    install(TARGETS memory memory_headers
            RUNTIME COMPONENT memory
            LIBRARY COMPONENT memory
            NAMELINK_COMPONENT memory
            ARCHIVE COMPONENT memory
            INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

    # Install the generated export header
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/include/memory/${EXPORT_HEADER_FILE}
            COMPONENT memory
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/memory)
endif()
