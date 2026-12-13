# CMake building blocks for LPC111x firmware.
#
# Firmware with the memory layout of the Selfbus apps, after add_executable(<target> ...) without start-up code:
#   include(<path to>/lpc11xx/lpc11xx_firmware.cmake)
#   sb_lpc11xx_firmware(<target> <flashEnd> [FLASH_START <address>] [STACK_SIZE <bytes>])
# It adds startup_lpc11xx.cpp and libc_stubs.cpp, generates the linker script from lpc11xx_app.ld.in (sections from
# lpc11xx_app_sections.ld) and checks the image.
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
