# ─────────────────────────────────────────────────────────────────────────────
# Target: c_containers
# Alias: c_containers::c_containers
# Type: Shared Library
# Dependencies: c_containers::c_containers_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_library(c_containers SHARED)

# Target alias
add_library(c_containers::c_containers ALIAS c_containers)

# Target sources
target_sources(c_containers
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/c_containers.c
)

# Target dependencies
target_link_libraries(c_containers
    PUBLIC
        c_containers::c_containers_headers
)

# Export configuration
include(GenerateExportHeader)

if(BUILD_SHARED_LIBS)
    # Export file name for a shared build
    set(EXPORT_HEADER_FILE export_shared.h)

    # Primary target properties
    set_target_properties(c_containers PROPERTIES
            OUTPUT_NAME c_containers
            VERSION ${PROJECT_VERSION}
            SOVERSION ${PROJECT_VERSION_MAJOR}
            C_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN ON
    )

    # Define compile definitions
    target_compile_definitions(c_containers
            PUBLIC
                $<$<NOT:$<BOOL:${BUILD_SHARED_LIBS}>>:C_CONTAINERS_STATIC_DEFINE>
    )
else()
    # Export file name for a static build
    set(EXPORT_HEADER_FILE export_static.h)

    # Primary target properties
    set_target_properties(c_containers PROPERTIES
            OUTPUT_NAME c_containers
            VERSION ${PROJECT_VERSION}
            SOVERSION ${PROJECT_VERSION_MAJOR}
            POSITION_INDEPENDENT_CODE ON
    )

    # A static build must see the STATIC_DEFINE guard from the generated export header
    target_compile_definitions(c_containers
            PUBLIC
                C_CONTAINERS_STATIC_DEFINE
    )
endif()

# Generate the export header into the build tree
generate_export_header(c_containers
        EXPORT_FILE_NAME include/c_containers/${EXPORT_HEADER_FILE}
)

# Make the generated export header visible to this target and its consumers
target_include_directories(c_containers
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if(NOT CMAKE_SKIP_INSTALL_RULES)
    include(GNUInstallDirs)

    # Install the library target (Conan/CMakeDeps provides the config + targets files)
    install(TARGETS c_containers c_containers_headers
            RUNTIME COMPONENT c_containers
            LIBRARY COMPONENT c_containers
            NAMELINK_COMPONENT c_containers
            ARCHIVE COMPONENT c_containers
            INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

    # Install the generated export header
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/include/c_containers/${EXPORT_HEADER_FILE}
            COMPONENT c_containers
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/c_containers)
endif()
