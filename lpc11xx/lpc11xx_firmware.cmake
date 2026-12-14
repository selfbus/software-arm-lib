# CMake building blocks for LPC111x firmware.
#
# Firmware with the memory layout of the Selfbus apps, after add_executable(<target> ...) without start-up code:
#   include(<path to>/lpc11xx/lpc11xx_firmware.cmake)
#   sb_lpc11xx_firmware(<target> <flashEnd> [FLASH_START <address>] [STACK_SIZE <bytes>])
# It adds startup_lpc11xx.cpp and libc_stubs.cpp, generates the linker script from lpc11xx_app.ld.in (sections from
# lpc11xx_app_sections.ld) and checks the image.
#
# One firmware target per build variant of an app, named <project>[_<variant>][_Flashstart_<address>]:
#   sb_lpc11xx_add_app_variant(<variant> FLASH_END <address> SOURCES <files...>
#       [INCLUDE_DIRECTORIES <dirs...>] [DEFINES <defines...>] [LIBRARIES <targets...>]
#       [FLASH_START <address> [CONFIGURATIONS <configs...>]] [VERSION <version>] [STACK_SIZE <bytes>]
#       [DEBUG_OPTIMIZATION <option>] [RELEASE_LIBRARIES <targets...>])
#
# Apps that link the MCUXpresso project "logger" (-llogger) create the library logger_arm once and link it
# before sblib_arm:
#   sb_lpc11xx_add_logger()
#   sb_lpc11xx_add_app_variant(... LIBRARIES CMSIS_CORE_LPC11xx_arm logger_arm sblib_arm)
#
# A Debug configuration that links the Release builds of libraries in MCUXpresso (e.g. sblib/Release), because the
# image with the Debug libraries does not fit into the flash, names them in RELEASE_LIBRARIES; the Debug build then
# links their release instances <library>_release (sb_lpc11xx_add_release_library()):
#   sb_lpc11xx_add_app_variant(... LIBRARIES CMSIS_CORE_LPC11xx_arm sblib_arm RELEASE_LIBRARIES sblib_arm)
#
# Firmware with its own linker script (bootloader, bootloaderupdater), after the POST_BUILD command that creates
# the .bin image:
#   sb_lpc11xx_check_image(<target> <binFile> [FLASH_START <address>])
#
# The check script check_lpc_image.cmake is taken from the directory of this file.

# Stops the build if the image is not a valid LPC image: the sum of the first eight words (vector table checksum)
# must be 0, an image starting at 0x0 must not have a code read protection value in the word at 0x2FC.
# Runs check_lpc_image.cmake as POST_BUILD command of the target.
#   target:  executable target
#   binFile: the .bin image, created by an earlier POST_BUILD command of the target
#   FLASH_START: optional, start address of an image behind the Selfbus bootloader, e.g. 0x3000 (default 0x0)
function(sb_lpc11xx_check_image target binFile)
    cmake_parse_arguments(PARSE_ARGV 2 _arg "" "FLASH_START" "")
    if(_arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "sb_lpc11xx_check_image(): unknown arguments ${_arg_UNPARSED_ARGUMENTS}")
    endif()
    if(_arg_KEYWORDS_MISSING_VALUES)
        message(FATAL_ERROR "sb_lpc11xx_check_image(): ${_arg_KEYWORDS_MISSING_VALUES} needs a value")
    endif()
    if(DEFINED _arg_FLASH_START)
        set(_checkFlashStart -DFLASH_START=${_arg_FLASH_START})
    else()
        set(_checkFlashStart "")
    endif()
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -DIMAGE=${binFile} ${_checkFlashStart}
                -P ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/check_lpc_image.cmake
        VERBATIM
    )
endfunction()

# Adds the start-up code to a firmware target and links it with its own linker script.
#   target:   executable target
#   flashEnd: end of the flash area usable for code (start of the UserEeprom sector), e.g. 0xF000
#   FLASH_START: optional, start address of an image behind the Selfbus bootloader, e.g. 0x3000 (default 0x0),
#             must be > 0x0, < flashEnd and a multiple of the flash sector size 0x1000 (LPC1115: 4 KB sectors).
#             RAM then starts at 0x100000d4: the bootloader copies the vector table (192 bytes) to the start of
#             the RAM and expects the BootloaderDescriptor (20 bytes) behind it
#             (firmware_updater/bootloader/src/bootloader.cpp, jumpToApplication()).
#   STACK_SIZE: optional, stack reserve __StackSize, _sbrk() keeps the heap below it (default 0x800)
# Writes <name>.map, <name>.hex and <name>.bin next to the executable (<name> = OUTPUT_NAME or target name).
# Every image: stops the build if the sum of the first eight words (vector table checksum) is not 0. Images starting
# at 0x0 are also checked for a code read protection value in the word at 0x2FC.
function(sb_lpc11xx_firmware target flashEnd)
    cmake_parse_arguments(PARSE_ARGV 2 _arg "" "FLASH_START;STACK_SIZE" "")
    if(_arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "sb_lpc11xx_firmware(): unknown arguments ${_arg_UNPARSED_ARGUMENTS}")
    endif()
    if(_arg_KEYWORDS_MISSING_VALUES)
        message(FATAL_ERROR "sb_lpc11xx_firmware(): ${_arg_KEYWORDS_MISSING_VALUES} needs a value")
    endif()
    set(SB_LPC11XX_DIR "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    set(SB_LPC11XX_STACK_SIZE "0x800")
    if(DEFINED _arg_STACK_SIZE)
        if(NOT _arg_STACK_SIZE MATCHES "^(0x[0-9A-Fa-f]+|[0-9]+)$")
            message(FATAL_ERROR "sb_lpc11xx_firmware(): STACK_SIZE must be a number, not '${_arg_STACK_SIZE}'")
        endif()
        set(SB_LPC11XX_STACK_SIZE "${_arg_STACK_SIZE}")
    endif()
    if(DEFINED _arg_FLASH_START)
        if(NOT _arg_FLASH_START MATCHES "^0x[0-9A-Fa-f]+$")
            message(FATAL_ERROR "sb_lpc11xx_firmware(): FLASH_START must be a hex address, not '${_arg_FLASH_START}'")
        endif()
        # The image must start behind the bootloader and below flashEnd, otherwise the flash length is zero or negative
        math(EXPR _flashStart "${_arg_FLASH_START}")
        math(EXPR _flashEnd "${flashEnd}")
        if(_flashStart LESS_EQUAL 0 OR _flashStart GREATER_EQUAL _flashEnd)
            message(FATAL_ERROR
                "sb_lpc11xx_firmware(): FLASH_START ${_arg_FLASH_START} must be > 0x0 and < flashEnd ${flashEnd}")
        endif()
        # Flash is erased per sector: an image that does not start at a sector boundary shares its first sector
        # with the bootloader
        math(EXPR _sectorOffset "${_flashStart} % 0x1000")
        if(NOT _sectorOffset EQUAL 0)
            message(FATAL_ERROR "sb_lpc11xx_firmware(): FLASH_START ${_arg_FLASH_START}"
                " must be a multiple of the flash sector size 0x1000")
        endif()
    endif()

    get_target_property(_name ${target} OUTPUT_NAME)
    if(NOT _name)
        set(_name "${target}")
    endif()

    set(SB_LPC11XX_LD_TARGET "${target}")
    if(NOT DEFINED _arg_FLASH_START)
        set(SB_LPC11XX_FLASH_ORIGIN "0x0")
        set(SB_LPC11XX_FLASH_LENGTH "${flashEnd}")
        set(SB_LPC11XX_RAM_ORIGIN "0x10000000")
        set(SB_LPC11XX_RAM_LENGTH "0x2000")
    else()
        math(EXPR SB_LPC11XX_FLASH_LENGTH "${flashEnd} - ${_arg_FLASH_START}" OUTPUT_FORMAT HEXADECIMAL)
        set(SB_LPC11XX_FLASH_ORIGIN "${_arg_FLASH_START}")
        set(SB_LPC11XX_RAM_ORIGIN "0x100000d4") # vector table (192 bytes) + BootloaderDescriptor (20 bytes)
        set(SB_LPC11XX_RAM_LENGTH "0x1f2c")
    endif()
    set(_linkerScript "${CMAKE_CURRENT_BINARY_DIR}/linkscripts/${target}.ld")
    configure_file("${SB_LPC11XX_DIR}/lpc11xx_app.ld.in" "${_linkerScript}" @ONLY)

    target_sources(${target} PRIVATE
        ${SB_LPC11XX_DIR}/libc_stubs.cpp
        ${SB_LPC11XX_DIR}/startup_lpc11xx.cpp
    )
    set_property(TARGET ${target} APPEND PROPERTY
        LINK_DEPENDS "${_linkerScript}" "${SB_LPC11XX_DIR}/lpc11xx_app_sections.ld")
    target_link_options(${target} PRIVATE
        -T "${_linkerScript}"
        -Xlinker -Map=$<TARGET_FILE_DIR:${target}>/${_name}.map
    )

    set(_base "$<TARGET_FILE_DIR:${target}>/${_name}")
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${target}>
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${target}> ${_base}.hex
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${target}> ${_base}.bin
        VERBATIM
    )
    # Stop if the vector table checksum of the image is wrong (every image) or, for an image at 0x0,
    # the word at 0x2FC is a code read protection value
    if(DEFINED _arg_FLASH_START)
        sb_lpc11xx_check_image(${target} ${_base}.bin FLASH_START ${_arg_FLASH_START})
    else()
        sb_lpc11xx_check_image(${target} ${_base}.bin)
    endif()
endfunction()

# Adds the firmware target of one build variant, project and variant named as in the MCUXpresso project:
#   <project>[_<variant>][_Flashstart_<address>]_v<version>.axf (+ .map, .hex, .bin), <project> = PROJECT_NAME.
#   variant:     variant name as in the MCUXpresso build configuration without Debug/Release, e.g. "o8_4t_bf_ha";
#                "" for an app with only the configurations Debug and Release
#   FLASH_END:   end of the flash area usable for code (start of the UserEeprom sector), e.g. 0xF000
#   SOURCES:     sources of the app, without start-up code (added by sb_lpc11xx_firmware())
#   INCLUDE_DIRECTORIES, DEFINES, LIBRARIES: optional, private include directories, compile definitions
#                (common and variant specific) and link libraries of the target
#   FLASH_START: optional, start address of an image behind the Selfbus bootloader, e.g. 0x3000
#   CONFIGURATIONS: optional with FLASH_START, the configurations of the bootloader variant in MCUXpresso,
#                Debug and/or Release (default Release), see below
#   VERSION:     optional, software version in the artifact names (default PROJECT_VERSION)
#   STACK_SIZE:  optional, see sb_lpc11xx_firmware()
#   DEBUG_OPTIMIZATION: optional, optimization option of the app sources in Debug, e.g. -Os (default -O0),
#                as the optimization level of the MCUXpresso Debug configuration
#   RELEASE_LIBRARIES: optional, libraries of LIBRARIES that the Debug build links in their Release build, as the
#                MCUXpresso Debug configuration (library path <library>/Release); the Release build is unchanged
# Compiles with -O0 (or DEBUG_OPTIMIZATION) in Debug, otherwise -Os.
# Standalone targets (from 0x0) are part of "all" and of <project>_all.
# Bootloader variants (FLASH_START) are not part of "all". Most of them are Release only in MCUXpresso, Debug images
# mostly do not fit between the bootloader and the UserEeprom sector. A bootloader variant with the configuration
# Release is part of <project>_flashstart, with the configuration Debug of <project>_flashstart_debug
# (for the Debug presets).
function(sb_lpc11xx_add_app_variant variant)
    cmake_parse_arguments(PARSE_ARGV 1 _arg "" "FLASH_END;FLASH_START;VERSION;STACK_SIZE;DEBUG_OPTIMIZATION"
        "SOURCES;INCLUDE_DIRECTORIES;DEFINES;LIBRARIES;CONFIGURATIONS;RELEASE_LIBRARIES")
    if(_arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "sb_lpc11xx_add_app_variant(): unknown arguments ${_arg_UNPARSED_ARGUMENTS}")
    endif()
    if(_arg_KEYWORDS_MISSING_VALUES)
        message(FATAL_ERROR "sb_lpc11xx_add_app_variant(): ${_arg_KEYWORDS_MISSING_VALUES} needs a value")
    endif()
    if(NOT DEFINED _arg_FLASH_END OR NOT _arg_SOURCES)
        message(FATAL_ERROR "sb_lpc11xx_add_app_variant(): FLASH_END and SOURCES are required")
    endif()
    set(_configurations "Release")
    if(DEFINED _arg_CONFIGURATIONS)
        if(NOT DEFINED _arg_FLASH_START)
            message(FATAL_ERROR "sb_lpc11xx_add_app_variant(): CONFIGURATIONS needs FLASH_START")
        endif()
        foreach(_config IN LISTS _arg_CONFIGURATIONS)
            if(NOT _config MATCHES "^(Debug|Release)$")
                message(FATAL_ERROR "sb_lpc11xx_add_app_variant(): CONFIGURATIONS must be Debug and/or Release,"
                    " not '${_config}'")
            endif()
        endforeach()
        set(_configurations "${_arg_CONFIGURATIONS}")
    endif()
    set(_debugOptimization "-O0")
    if(DEFINED _arg_DEBUG_OPTIMIZATION)
        if(NOT _arg_DEBUG_OPTIMIZATION MATCHES "^-O([0-3gsz]|fast)?$")
            message(FATAL_ERROR "sb_lpc11xx_add_app_variant(): DEBUG_OPTIMIZATION must be -O<level>,"
                " not '${_arg_DEBUG_OPTIMIZATION}'")
        endif()
        set(_debugOptimization "${_arg_DEBUG_OPTIMIZATION}")
    endif()
    # Debug links the release instance of each library in RELEASE_LIBRARIES, at the same place in the link order
    foreach(_library IN LISTS _arg_RELEASE_LIBRARIES)
        if(NOT _library IN_LIST _arg_LIBRARIES)
            message(FATAL_ERROR "sb_lpc11xx_add_app_variant(): RELEASE_LIBRARIES ${_library} is not in LIBRARIES")
        endif()
    endforeach()
    set(_libraries "")
    foreach(_library IN LISTS _arg_LIBRARIES)
        if(_library IN_LIST _arg_RELEASE_LIBRARIES)
            sb_lpc11xx_add_release_library(${_library})
            list(APPEND _libraries "$<IF:$<CONFIG:Debug>,${_library}_release,${_library}>")
        else()
            list(APPEND _libraries "${_library}")
        endif()
    endforeach()
    set(_version "${PROJECT_VERSION}")
    if(DEFINED _arg_VERSION)
        set(_version "${_arg_VERSION}")
    endif()

    set(target "${PROJECT_NAME}")
    set(_firmwareArgs "")
    if(NOT variant STREQUAL "")
        string(APPEND target "_${variant}")
    endif()
    if(DEFINED _arg_FLASH_START)
        string(APPEND target "_Flashstart_${_arg_FLASH_START}")
        list(APPEND _firmwareArgs FLASH_START ${_arg_FLASH_START})
    endif()
    if(DEFINED _arg_STACK_SIZE)
        list(APPEND _firmwareArgs STACK_SIZE ${_arg_STACK_SIZE})
    endif()

    add_executable(${target} ${_arg_SOURCES})
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME "${target}_v${_version}"
        SUFFIX ".axf"
    )
    target_include_directories(${target} PRIVATE ${_arg_INCLUDE_DIRECTORIES})
    target_compile_definitions(${target} PRIVATE ${_arg_DEFINES})
    target_compile_options(${target} PRIVATE
        $<$<CONFIG:Debug>:${_debugOptimization}>
        $<$<NOT:$<CONFIG:Debug>>:-Os>
    )
    target_link_libraries(${target} PRIVATE ${_libraries})
    # Linker script, .map, .hex, .bin and CRP check
    sb_lpc11xx_firmware(${target} ${_arg_FLASH_END} ${_firmwareArgs})

    if(NOT DEFINED _arg_FLASH_START)
        set(_groups "${PROJECT_NAME}_all")
    else()
        set_target_properties(${target} PROPERTIES EXCLUDE_FROM_ALL TRUE)
        set(_groups "")
        if("Release" IN_LIST _configurations)
            list(APPEND _groups "${PROJECT_NAME}_flashstart")
        endif()
        if("Debug" IN_LIST _configurations)
            list(APPEND _groups "${PROJECT_NAME}_flashstart_debug")
        endif()
    endif()
    foreach(_group IN LISTS _groups)
        if(NOT TARGET ${_group})
            add_custom_target(${_group})
        endif()
        add_dependencies(${_group} ${target})
    endforeach()
endfunction()

# Adds the static library logger_arm with serPrintf() from the logging directory of the sblib repository, as the
# MCUXpresso project "logger" that apps link with -llogger. Definitions as in that project (NDEBUG in all
# configurations).
# The sblib option SBLIB_LOGGING is not used: it adds logger.cpp to every target linking sblib_arm, also to Release.
# Call after add_subdirectory(${SBLIB_PATH} sblib_arm); further calls do nothing.
function(sb_lpc11xx_add_logger)
    if(TARGET logger_arm)
        return()
    endif()
    set(_loggingDir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../logging")
    if(NOT EXISTS "${_loggingDir}/logging.cmake")
        message(FATAL_ERROR "logging directory not found (${_loggingDir})")
    endif()
    include(${_loggingDir}/logging.cmake)
    list(TRANSFORM SBLIB_LOGGING_SRC PREPEND "${_loggingDir}/")
    add_library(logger_arm STATIC ${SBLIB_LOGGING_SRC})
    target_include_directories(logger_arm PUBLIC ${_loggingDir}/inc)
    target_compile_definitions(logger_arm PRIVATE
        __LPC11XX__
        NDEBUG
    )
    # sblib_arm brings its include directories and the definitions __USE_CMSIS, __NEWLIB__, CORE_M0
    target_link_libraries(logger_arm PUBLIC sblib_arm)
endfunction()

# Adds <library>_release, the release instance of the static library target <library>: the same sources (taken from the
# target, not copied), include directories, definitions and options, compiled with the Release flags and definitions
# also in Debug, see RELEASE_LIBRARIES of sb_lpc11xx_add_app_variant(). Libraries that <library> links get their
# release instance, too. Each instance has its own binary directory <library>_release (library_release/CMakeLists.txt),
# because the flags of a configuration (CMAKE_<LANG>_FLAGS_DEBUG) can only be changed per directory. It is not part
# of "all". Further calls for the same library do nothing.
function(sb_lpc11xx_add_release_library library)
    if(TARGET ${library}_release)
        return()
    endif()
    if(NOT TARGET ${library})
        message(FATAL_ERROR "sb_lpc11xx_add_release_library(): ${library} is not a target")
    endif()
    set(SB_LPC11XX_RELEASE_LIBRARY "${library}")
    add_subdirectory(${CMAKE_CURRENT_FUNCTION_LIST_DIR}/library_release ${CMAKE_BINARY_DIR}/${library}_release
        EXCLUDE_FROM_ALL)
endfunction()
