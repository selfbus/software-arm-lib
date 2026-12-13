/*
 * Linker script of the MCUXpresso configurations whose image starts at 0x0. Same layout as sb_lpc11xx_firmware()
 * without FLASH_START; sections and symbols are in lpc11xx_app_sections.ld.
 *
 * Every MCUXpresso project links this directory as src/lpc11xx and passes
 * -L "${workspace_loc:/${ProjName}/src/lpc11xx}"
 * together with -T lpc11xx_mcux_standalone.ld; ld finds both scripts only through this search path.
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
    flash (rx) : ORIGIN = 0x0, LENGTH = SB_FLASH_END
    ram (rwx) : ORIGIN = 0x10000000, LENGTH = 0x2000
}

__StackSize = SB_STACK_SIZE;

INCLUDE lpc11xx_app_sections.ld
