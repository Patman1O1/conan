# Load the debug and release variables
file(GLOB DATA_FILES "${CMAKE_CURRENT_LIST_DIR}/ctmpl-*-data.cmake")

foreach(f ${DATA_FILES})
    include(${f})
endforeach()

# Create the targets for all the components
foreach(_COMPONENT ${ctmpl_COMPONENT_NAMES} )
    if(NOT TARGET ${_COMPONENT})
        add_library(${_COMPONENT} INTERFACE IMPORTED)
        message(${ctmpl_MESSAGE_MODE} "Conan: Component target declared '${_COMPONENT}'")
    endif()
endforeach()

if(NOT TARGET ctmpl::ctmpl)
    add_library(ctmpl::ctmpl INTERFACE IMPORTED)
    message(${ctmpl_MESSAGE_MODE} "Conan: Target declared 'ctmpl::ctmpl'")
endif()
# Load the debug and release library finders
file(GLOB CONFIG_FILES "${CMAKE_CURRENT_LIST_DIR}/ctmpl-Target-*.cmake")

foreach(f ${CONFIG_FILES})
    include(${f})
endforeach()