/*
 * Linker script for bootloader (LPC1115/303)
 *
 * Defines the memory regions, the stack reserve and the size check of the bootloader. The sections (start-up code,
 * heap, checksum of the vectors 0..6, image symbols) are those of lpc11xx/lpc11xx_app_sections.ld, included below.
 *
 * Copyright 2008-2013 Code Red Technologies Ltd,
 * Copyright 2013-2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 * Generated linker script file for LPC1115/303
 * Created from linkscript.ldt by FMCreateLinkLibraries
 * Using Freemarker v2.3.30
 * MCUXpresso IDE v25.6 [Build 136] [2025-06-27] on 18.03.2026, 16:14:34
 */

MEMORY
{
  /* Define each memory region */
  MFlash64 (rx) : ORIGIN = 0x0, LENGTH = 0x10000 /* 64K bytes (alias Flash) */
  RamLoc8 (rwx) : ORIGIN = 0x10000100, LENGTH = 0x1f00 /* 7936 bytes (alias RAM) */
}

  /* Define a symbol for the top of each memory region */
  __base_MFlash64 = 0x0  ; /* MFlash64 */
  __base_Flash = 0x0 ; /* Flash */
  __top_MFlash64 = 0x0 + 0x10000 ; /* 64K bytes */
  __top_Flash = 0x0 + 0x10000 ; /* 64K bytes */
  __base_RamLoc8 = 0x10000100  ; /* RamLoc8 */
  __base_RAM = 0x10000100 ; /* RAM */
  __top_RamLoc8 = 0x10000100 + 0x1f00 ; /* 7936 bytes */
  __top_RAM = 0x10000100 + 0x1f00 ; /* 7936 bytes */

/* Stack reserve, _sbrk() keeps the heap below __StackLimit.
 * 2 KB: for the call chain of main() and the interrupt handlers, the heap gets the rest of the RAM.
 */
__StackSize = 0x800;

/* Sections of the library. The path is relative to the directory of this script, CMake passes it with -L. */
INCLUDE ../../../lpc11xx/lpc11xx_app_sections.ld

/* The Release image must end before the boot descriptor block, the flash page in front of the application
 * (bootDescriptorBlockAddress() in inc/boot_descriptor_block.h; the updater erases it). CMake passes
 * --defsym=__bootloader_image_limit=0x2F00 for Release; without it the limit is the end of the flash.
 */
PROVIDE(__bootloader_image_limit = __top_MFlash64);
ASSERT(_image_end <= __bootloader_image_limit,
       "Bootloader image reaches the boot descriptor block (__bootloader_image_limit)")
