/*
 * Linker script of the MCUXpresso configurations "Flashstart 0x7000": image behind a Debug build of the Selfbus
 * bootloader. As lpc11xx_mcux_flashstart_0x3000.ld, only the flash starts at 0x7000.
 *
 * Every MCUXpresso project links this directory as src/lpc11xx and passes
 * -L "${workspace_loc:/${ProjName}/src/lpc11xx}"
 * together with -T lpc11xx_mcux_flashstart_0x7000.ld; ld finds both scripts only through this search path.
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
    flash (rx) : ORIGIN = 0x7000, LENGTH = SB_FLASH_END - 0x7000
    ram (rwx) : ORIGIN = 0x100000D4, LENGTH = 0x2000 - 0xD4
}

__StackSize = SB_STACK_SIZE;

INCLUDE lpc11xx_app_sections.ld
