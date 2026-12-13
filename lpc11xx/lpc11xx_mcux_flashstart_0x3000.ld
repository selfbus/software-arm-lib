/*
 * Linker script of the MCUXpresso configurations "Flashstart 0x3000": image behind the Selfbus bootloader. Same
 * layout as sb_lpc11xx_firmware() with FLASH_START 0x3000; sections and symbols are in lpc11xx_app_sections.ld.
 * The RAM starts behind the vector table copy and the BootloaderDescriptor (192 + 20 bytes, see
 * lpc11xx_app.ld.in).
 *
 * Every MCUXpresso project links this directory as src/lpc11xx and passes
 * -L "${workspace_loc:/${ProjName}/src/lpc11xx}"
 * together with -T lpc11xx_mcux_flashstart_0x3000.ld; ld finds both scripts only through this search path.
 * Values of a project in its .cproject (linker, other options):
 *   --defsym=SB_FLASH_END=<first address behind the image area>   default 0xF000
 *   --defsym=SB_STACK_SIZE=<bytes kept for the stack>             default 0x800
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

PROVIDE(SB_FLASH_END = 0xF000);
PROVIDE(SB_STACK_SIZE = 0x800);

MEMORY
{
    flash (rx) : ORIGIN = 0x3000, LENGTH = SB_FLASH_END - 0x3000
    ram (rwx) : ORIGIN = 0x100000D4, LENGTH = 0x2000 - 0xD4
}

__StackSize = SB_STACK_SIZE;

INCLUDE lpc11xx_app_sections.ld
