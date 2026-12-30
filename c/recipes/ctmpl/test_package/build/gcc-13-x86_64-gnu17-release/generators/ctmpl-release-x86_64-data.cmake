########### AGGREGATED COMPONENTS AND DEPENDENCIES FOR THE MULTI CONFIG #####################
#############################################################################################

set(ctmpl_COMPONENT_NAMES "")
if(DEFINED ctmpl_FIND_DEPENDENCY_NAMES)
  list(APPEND ctmpl_FIND_DEPENDENCY_NAMES )
  list(REMOVE_DUPLICATES ctmpl_FIND_DEPENDENCY_NAMES)
else()
  set(ctmpl_FIND_DEPENDENCY_NAMES )
endif()

########### VARIABLES #######################################################################
#############################################################################################
set(ctmpl_PACKAGE_FOLDER_RELEASE "/tmp/ch/p/b/ctmpl71c2318437d0f/p")
set(ctmpl_BUILD_MODULES_PATHS_RELEASE )


set(ctmpl_INCLUDE_DIRS_RELEASE "${ctmpl_PACKAGE_FOLDER_RELEASE}/include")
set(ctmpl_RES_DIRS_RELEASE )
set(ctmpl_DEFINITIONS_RELEASE )
set(ctmpl_SHARED_LINK_FLAGS_RELEASE )
set(ctmpl_EXE_LINK_FLAGS_RELEASE )
set(ctmpl_OBJECTS_RELEASE )
set(ctmpl_COMPILE_DEFINITIONS_RELEASE )
set(ctmpl_COMPILE_OPTIONS_C_RELEASE )
set(ctmpl_COMPILE_OPTIONS_CXX_RELEASE )
set(ctmpl_LIB_DIRS_RELEASE )
set(ctmpl_BIN_DIRS_RELEASE )
set(ctmpl_LIBRARY_TYPE_RELEASE UNKNOWN)
set(ctmpl_IS_HOST_WINDOWS_RELEASE 0)
set(ctmpl_LIBS_RELEASE )
set(ctmpl_SYSTEM_LIBS_RELEASE )
set(ctmpl_FRAMEWORK_DIRS_RELEASE )
set(ctmpl_FRAMEWORKS_RELEASE )
set(ctmpl_BUILD_DIRS_RELEASE )
set(ctmpl_NO_SONAME_MODE_RELEASE FALSE)


# COMPOUND VARIABLES
set(ctmpl_COMPILE_OPTIONS_RELEASE
    "$<$<COMPILE_LANGUAGE:CXX>:${ctmpl_COMPILE_OPTIONS_CXX_RELEASE}>"
    "$<$<COMPILE_LANGUAGE:C>:${ctmpl_COMPILE_OPTIONS_C_RELEASE}>")
set(ctmpl_LINKER_FLAGS_RELEASE
    "$<$<STREQUAL:$<TARGET_PROPERTY:TYPE>,SHARED_LIBRARY>:${ctmpl_SHARED_LINK_FLAGS_RELEASE}>"
    "$<$<STREQUAL:$<TARGET_PROPERTY:TYPE>,MODULE_LIBRARY>:${ctmpl_SHARED_LINK_FLAGS_RELEASE}>"
    "$<$<STREQUAL:$<TARGET_PROPERTY:TYPE>,EXECUTABLE>:${ctmpl_EXE_LINK_FLAGS_RELEASE}>")


set(ctmpl_COMPONENTS_RELEASE )