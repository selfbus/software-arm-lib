/*
 * Linker script of the bootloader (LPC1115), MCUXpresso and CMake: memory layout, stack reserve and size limit.
 * Sections and symbols are in lpc11xx/lpc11xx_app_sections.ld of the library.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

/* The first 256 bytes of the RAM are not used by the bootloader */
MEMORY
{
    flash (rx) : ORIGIN = 0x0, LENGTH = 0x10000
    ram (rwx) : ORIGIN = 0x10000100, LENGTH = 0x2000 - 0x100
}

/* 2 KB for main() and the interrupt handlers, the heap gets the rest */
__StackSize = 0x800;

/* MCUXpresso resolves the path from the build folder firmware_updater/bootloader/<configuration>, CMake from the
 * folder of this script (-L); both are three levels below the root of the library. */
INCLUDE ../../../lpc11xx/lpc11xx_app_sections.ld

/* The Release image has to end before the boot descriptor block in the flash page below the application at 0x3000
 * (bootDescriptorBlockAddress() in inc/boot_descriptor_block.h). CMake and the Release configurations of
 * MCUXpresso pass --defsym=__bootloader_image_limit=0x2F00. A Debug bootloader does not fit there and is only
 * limited by the end of the flash. */
PROVIDE(__bootloader_image_limit = __top_Flash);
ASSERT(_image_end <= __bootloader_image_limit,
       "Bootloader image reaches the boot descriptor block (__bootloader_image_limit, Release 0x2F00)")
