# CMake building blocks for LPC111x firmware.
#
# Usage in the CMakeLists.txt of a firmware, after the POST_BUILD command that creates the .bin image:
#   include(<path to>/lpc11xx/lpc11xx_firmware.cmake)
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
