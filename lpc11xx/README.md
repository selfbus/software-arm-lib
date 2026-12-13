# LPC11xx start-up code and build parts

Own start-up code, C library hooks and linker parts for LPC1115 firmware, used instead of the NXP start-up code
and the NXP run-time library. The directory is outside `sblib/` and outside every `src/`, so the MCUXpresso
project `sblib` does not compile it.

| File | Content |
|---|---|
| `startup_lpc11xx.cpp` | vector table, reset handler, default handlers |
| `libc_stubs.cpp` | `_sbrk()` (heap up to the stack reserve) and `abort()` (`fatalError()`) for newlib-nano |
| `lpc11xx_app_sections.ld` | common part of the linker scripts (libraries, sections, all symbols), included by the CMake, bootloader and MCUXpresso scripts |
| `lpc11xx_app.ld.in` | CMake template of the linker script (`MEMORY` with the regions `flash` and `ram`, `__StackSize`) |
| `lpc11xx_firmware.cmake` | `sb_lpc11xx_firmware()`, `sb_lpc11xx_check_image()`, `sb_lpc11xx_add_app_variant()`, `sb_lpc11xx_add_logger()`, `sb_lpc11xx_add_release_library()` |
| `check_lpc_image.cmake` | post-build check of an LPC image: vector table checksum, code read protection word |
| `library_release/` | release instances of libraries for Debug builds (`sb_lpc11xx_add_release_library()`) |
| `lpc11xx_mcux_standalone.ld` | linker script of the MCUXpresso configurations with flash start 0x0 |
| `lpc11xx_mcux_flashstart_0x3000.ld`, `lpc11xx_mcux_flashstart_0x7000.ld` | the same behind the bootloader |
| `check_lpc_image.sh` | the same image check for the post-build step of MCUXpresso |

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

## MCUXpresso

An MCUXpresso project links this directory as the folder `src/lpc11xx` in its `.project` (examples:
`PARENT-2-PROJECT_LOC/lpc11xx`), so the IDE compiles `startup_lpc11xx.cpp` and `libc_stubs.cpp` with the project.
A configuration with flash start 0x0 turns "Manage linker script" off, names `lpc11xx_mcux_standalone.ld` without
a path and adds to the linker options:

- `-L "${workspace_loc:/${ProjName}/src/lpc11xx}"`, the search path for the script and its `INCLUDE`
- `-Xlinker --require-defined=Reset_Handler`, the link stops if the start-up code is missing
- `-Xlinker --undefined=NMI_Handler` and `-Xlinker --undefined=HardFault_Handler`, as the CMake toolchain does

A configuration behind the bootloader names `lpc11xx_mcux_flashstart_0x3000.ld` or `lpc11xx_mcux_flashstart_0x7000.ld`
instead; its RAM starts at 0x100000D4, behind the vector table copied by the bootloader and the
`BootloaderDescriptor`.

Another flash end or stack reserve is set with `-Xlinker --defsym=SB_FLASH_END=<address>` or
`-Xlinker --defsym=SB_STACK_SIZE=<size>` (defaults 0xF000 and 0x800). Keep these values in line with the CMake build
of the project.

The pre-build step `rm -f *.bin *.hex` removes the images of an older build. The post-build step runs the image check
before it creates the images:
`sh "${workspace_loc:/${ProjName}/src/lpc11xx}/check_lpc_image.sh" "${BuildArtifactFileName}" && ...`.
The script checks images with flash start 0x0 only.

Only the library and the include files come from the workspace project `sblib`. Import `sblib` and
`CMSIS_CORE_LPC11xx` from the same library clone as the project.
