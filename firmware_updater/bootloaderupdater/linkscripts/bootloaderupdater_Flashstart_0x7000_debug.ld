/*
 * Linker script of the bootloaderupdater at 0x7000 (LPC1115), MCUXpresso "Flashstart 0x7000 Debug": the Debug
 * bootloader (more than 0x3000 bytes) fits below the updater. As bootloaderupdater_Flashstart_0x3000_combined.ld
 * except for the flash start and the size check, which is always on here; change both together.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

/* The RAM ends 256 bytes below the end of the on-chip RAM, so the IAP RAM at the top stays free anyway */
MEMORY
{
    flash (rx) : ORIGIN = 0x7000, LENGTH = 0x10000 - 0x7000
    ram (rwx) : ORIGIN = 0x100000D4, LENGTH = 0x1F00 - 0xD4
}
__IapRamSize = 0;

/* 5.5 KB: main() has a 4 KB buffer on the stack, the rest is for its calls and the interrupt handlers */
__StackSize = 0x1600;

/* Path from the build folder firmware_updater/bootloaderupdater/<configuration>, three levels below the root of the
 * library */
INCLUDE ../../../lpc11xx/lpc11xx_app_sections.ld

/* The updater writes the embedded bootloader (src/bootloader_bin.s) below its own start */
ASSERT(incbin_bl_end - incbin_bl_start <= ORIGIN(flash), "Embedded bootloader does not fit below the updater")
