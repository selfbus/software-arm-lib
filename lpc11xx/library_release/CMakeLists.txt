# Release instance <library>_release of the static library SB_LPC11XX_RELEASE_LIBRARY, added by
# sb_lpc11xx_add_release_library() in ../lpc11xx_firmware.cmake (one binary directory per library).
# MCUXpresso links some Debug configurations with sblib/Release, CMSIS_CORE_LPC11xx/Release or logger/Release, because
# the image with the Debug libraries does not fit into the flash. In a multi-config build a target links the libraries
# of its own configuration, so this directory compiles the same sources again with the Release flags of the toolchain
# file also in the Debug configuration:
#   - CMAKE_<LANG>_FLAGS_DEBUG are the Release flags in this directory only (directory scope),
#   - sources, include directories, definitions, options and language standards are those of the library target
#     (a property set on the library is taken over with its value, also OFF, e.g. CXX_EXTENSIONS OFF),
#   - the compile definitions of the directory of the library (e.g. NDEBUG of the sblib) are set for this directory,
#   - $<CONFIG:Release> is true and $<CONFIG:Debug> is false in all of them, $<CONFIG> is Release,
#   - libraries it links are linked as their release instances.
# Not taken over: source file properties (set_source_files_properties), COMPILE_FEATURES, precompiled headers and
# INTERPROCEDURAL_OPTIMIZATION of the library target (none of the libraries uses them so far).
# The sources stay in the CMakeLists.txt of the library, nothing is copied.

set(_library "${SB_LPC11XX_RELEASE_LIBRARY}")
set(_release "${_library}_release")
foreach(_lang C CXX ASM)
    set(CMAKE_${_lang}_FLAGS_DEBUG "${CMAKE_${_lang}_FLAGS_RELEASE}")
endforeach()

get_target_property(_type ${_library} TYPE)
get_target_property(_imported ${_library} IMPORTED)
if(NOT _type STREQUAL "STATIC_LIBRARY" OR _imported)
    message(FATAL_ERROR "sb_lpc11xx_add_release_library(): ${_library} is not a static library built here")
endif()

# Values of the library with the configuration expressions evaluated for Release
function(_sb_lpc11xx_as_release out values)
    string(REPLACE "$<CONFIG:Release>" "1" values "${values}")
    string(REPLACE "$<CONFIG:Debug>" "0" values "${values}")
    string(REPLACE "$<CONFIG>" "Release" values "${values}")
    if(values MATCHES "\\$<CONFIG")
        message(FATAL_ERROR "sb_lpc11xx_add_release_library(): ${_library} uses a configuration expression"
            " other than $<CONFIG:Release>, $<CONFIG:Debug> or $<CONFIG>: ${values}")
    endif()
    set(${out} "${values}" PARENT_SCOPE)
endfunction()

get_target_property(_sourceDir ${_library} SOURCE_DIR)
get_target_property(_sources ${_library} SOURCES)
set(_releaseSources "")
foreach(_source IN LISTS _sources)
    if(NOT IS_ABSOLUTE "${_source}")
        set(_source "${_sourceDir}/${_source}")
    endif()
    list(APPEND _releaseSources "${_source}")
endforeach()
add_library(${_release} STATIC ${_releaseSources})

get_directory_property(_values DIRECTORY "${_sourceDir}" COMPILE_DEFINITIONS)
_sb_lpc11xx_as_release(_values "${_values}")
set_property(DIRECTORY PROPERTY COMPILE_DEFINITIONS "${_values}")

foreach(_property
        COMPILE_DEFINITIONS COMPILE_OPTIONS INCLUDE_DIRECTORIES
        C_STANDARD C_STANDARD_REQUIRED C_EXTENSIONS CXX_STANDARD CXX_STANDARD_REQUIRED CXX_EXTENSIONS
        INTERFACE_COMPILE_DEFINITIONS INTERFACE_COMPILE_OPTIONS INTERFACE_INCLUDE_DIRECTORIES INTERFACE_LINK_OPTIONS)
    get_property(_isSet TARGET ${_library} PROPERTY ${_property} SET)
    if(_isSet)
        get_target_property(_values ${_library} ${_property})
        _sb_lpc11xx_as_release(_values "${_values}")
        set_property(TARGET ${_release} PROPERTY ${_property} "${_values}")
    else()
        set_property(TARGET ${_release} PROPERTY ${_property})
    endif()
endforeach()

foreach(_property LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
    get_target_property(_values ${_library} ${_property})
    if(NOT _values)
        set(_values "")
    endif()
    set(_releaseValues "")
    foreach(_value IN LISTS _values)
        if(NOT TARGET "${_value}")
            message(FATAL_ERROR "sb_lpc11xx_add_release_library(): ${_library} links ${_value},"
                " only library targets are supported")
        endif()
        sb_lpc11xx_add_release_library(${_value})
        list(APPEND _releaseValues "${_value}_release")
    endforeach()
    set_property(TARGET ${_release} PROPERTY ${_property} "${_releaseValues}")
endforeach()
