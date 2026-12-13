/*
 * Linker script for bootloaderupdater, application at 0x3000 (LPC1115/303)
 *
 * Defines the memory regions and the stack reserve of the updater. The sections (start-up code, heap, checksum of
 * the vectors 0..6, image symbols) are those of lpc11xx/lpc11xx_app_sections.ld, included below.
 *
 * Copyright 2008-2013 Code Red Technologies Ltd,
 * Copyright 2013-2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 * Generated linker script file for LPC1115/303
 * Created from linkscript.ldt by FMCreateLinkLibraries
 * Using Freemarker v2.3.30
 * MCUXpresso IDE v25.6 [Build 136] [2025-06-27] on 21.04.2026, 03:20:31
 */

MEMORY
{
    /* Define each memory region */
    /******************************************************************
     * Selfbus Flash configuration using build config: Flashstart 0x3000 Debug *
    /******************************************************************/
    MFlash64 (rx) : ORIGIN = 0x3000, LENGTH = 0x10000 - 0x3000
    /****************************************************************
     * Selfbus RAM configuration using build config: Flashstart 0x3000 Debug *
    /****************************************************************/
    RamLoc8 (rwx) : ORIGIN = 0x100000d4, LENGTH = 0x1f00 - 0xd4
}

      /* Define a symbol for the top of each memory region */
      /******************************************************************
       * Selfbus Flash configuration using build config: Flashstart 0x3000 Debug *
      /******************************************************************/
      __base_MFlash64 = 0x3000; /* MFlash64 */
      __base_Flash = 0x3000; /* Flash */
      __top_MFlash64 = 0x10000 - 0x3000;
      __top_Flash = 0x10000 - 0x3000;
      /****************************************************************
       * Selfbus RAM configuration using build config: Flashstart 0x3000 Debug *
      /****************************************************************/
      __base_RamLoc8 = 0x100000d4; /* RamLoc8 */
      __base_RAM = 0x100000d4; /* RAM */
      __top_RamLoc8 = 0x100000d4 + 0x1f00 - 0xd4;
      __top_RAM = 0x100000d4 + 0x1f00 - 0xd4;

/* RamLoc8 of this script ends 256 bytes below the end of the RAM (0x10001f00), so the IAP RAM
 * (0x10001fe0 - 0x10001fff) is not touched and needs no deduction from __top_RamLoc8
 */
__IapRamSize = 0;

/* Stack reserve, _sbrk() keeps the heap below __StackLimit.
 * 5.5 KB: main() keeps a 4 KB buffer on the stack, the rest is for its call chain and the interrupt
 * handlers; the heap gets the rest of the RAM.
 */
__StackSize = 0x1600;

/* Sections of the library. The path is relative to the directory of this script, CMake passes it with -L. */
INCLUDE ../../../lpc11xx/lpc11xx_app_sections.ld
