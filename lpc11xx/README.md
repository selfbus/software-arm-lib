# LPC11xx start-up code and build parts

Own start-up code, C library hooks and linker parts for LPC1115 firmware, used instead of the NXP start-up code
and the NXP run-time library. The directory is outside `sblib/` and outside every `src/`, so the MCUXpresso
project `sblib` does not compile it.

| File | Content |
|---|---|
| `startup_lpc11xx.cpp` | vector table, reset handler, default handlers |
| `libc_stubs.cpp` | `_sbrk()` (heap up to the stack reserve) and `abort()` (`fatalError()`) for newlib-nano |
| `lpc11xx_app_sections.ld` | common part of the linker scripts (libraries, sections, all symbols), included by `lpc11xx_app.ld.in` and the bootloader scripts |
| `lpc11xx_app.ld.in` | CMake template of the linker script (`MEMORY` with the regions `flash` and `ram`, `__StackSize`) |
| `lpc11xx_firmware.cmake` | `sb_lpc11xx_firmware()`, `sb_lpc11xx_check_image()`, `sb_lpc11xx_add_app_variant()`, `sb_lpc11xx_add_logger()`, `sb_lpc11xx_add_release_library()` |
| `check_lpc_image.cmake` | post-build check of an LPC image: vector table checksum, code read protection word |
| `library_release/` | release instances of libraries for Debug builds (`sb_lpc11xx_add_release_library()`) |

## CMake

A firmware with the memory layout of the apps adds its target without start-up code and calls:

```cmake
include(<path to>/lpc11xx/lpc11xx_firmware.cmake)
sb_lpc11xx_firmware(<target> 0xF000)                    # flash 0x0 up to the UserEeprom sector
sb_lpc11xx_firmware(<target> 0xF000 FLASH_START 0x3000) # behind the Selfbus bootloader
```

`STACK_SIZE <bytes>` changes the stack reserve (default 0x800). The function writes `<name>.map`, `<name>.hex` and
`<name>.bin` and stops the build if the image check fails. Example: `examples/example-serial-soft_uart`.

Bootloader and bootloaderupdater have their own linker scripts, which include `lpc11xx_app_sections.ld`, and call
`sb_lpc11xx_check_image(<target> <binFile> [FLASH_START <address>])` after creating the `.bin`.

An app with several build variants adds one target per variant with `sb_lpc11xx_add_app_variant()`. Project and
variant are named as in the MCUXpresso project, the flash start comes last, so both images of a variant are listed
side by side (`<project>[_<variant>][_Flashstart_<address>]_v<version>.axf`):

```cmake
sb_lpc11xx_add_app_variant("" FLASH_END 0xF000 SOURCES ${APP_SOURCES} LIBRARIES CMSIS_CORE_LPC11xx_arm sblib_arm)
```

Apps that link the MCUXpresso project `logger` call `sb_lpc11xx_add_logger()` once and link `logger_arm` before
`sblib_arm`.

Some Debug configurations link the Release builds of the libraries in MCUXpresso, because the image with the Debug
libraries does not fit into the flash. Such a variant names these libraries in `RELEASE_LIBRARIES` of
`sb_lpc11xx_add_app_variant()`; its Debug build then links their release instances `<library>_release`.
