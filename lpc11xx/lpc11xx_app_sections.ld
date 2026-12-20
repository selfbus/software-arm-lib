/*
 * Common part of all LPC111x linker scripts of the library: libraries, output sections and the symbols that
 * start-up code, C library hooks, bootloader and tools read.
 *
 * The including script defines before the INCLUDE:
 *   MEMORY      regions "flash" (code, constants, initial values of .data) and "ram" (.data, .bss, heap, stack)
 *   __StackSize stack reserve in bytes
 *   __IapRamSize optional, bytes at the end of "ram" kept free for the IAP commands (default 32)
 * Including scripts: lpc11xx_app.ld.in (CMake), the scripts of the bootloader and the bootloaderupdater (relative
 * path, see there).
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

/* The toolchain files link with -nostdlib: C and C++ run-time of newlib-nano, libgcc and the crt objects for _init
 * and _fini. Their order is the link order. */
GROUP(libgcc.a libc_nano.a libstdc++_nano.a libm.a crti.o crtn.o crtbegin.o crtend.o)

ENTRY(Reset_Handler)

/* Memory symbols read by code and tools. The names with MFlash64 and RamLoc8 are kept for existing readers. */
__base_Flash = ORIGIN(flash);
__top_Flash = ORIGIN(flash) + LENGTH(flash);
__top_MFlash64 = __top_Flash;   /* MultiSensorAktor flash end check of the apps */
__base_RAM = ORIGIN(ram);       /* sblib bootloader_commands.cpp */
__base_RamLoc8 = ORIGIN(ram);   /* RAM report of the tools */
__top_RamLoc8 = ORIGIN(ram) + LENGTH(ram);

SECTIONS
{
    /* Flash image: vector table at the start (LPC boot ROM), then code and constants, then the tables of
     * __libc_init_array() (newlib), which startup_lpc11xx.cpp calls before main(). Gaps are erased flash. */
    .text : ALIGN(4)
    {
        KEEP(*(.isr_vector))
        . = ALIGN(4);
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);

        KEEP(*(.init))
        . = ALIGN(4);
        __preinit_array_start = .;
        KEEP(*(.preinit_array))
        __preinit_array_end = .;
        . = ALIGN(4);
        __init_array_start = .;
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
        KEEP(*(.init_array))
        __init_array_end = .;
        KEEP(*(.fini))
        . = ALIGN(4);
    } > flash =0xff

    /* Unwind tables of C++ and libgcc */
    .ARM.extab : ALIGN(4)
    {
        *(.ARM.extab*)
    } > flash
    .ARM.exidx : ALIGN(4)
    {
        __exidx_start = .;
        *(.ARM.exidx*)
        __exidx_end = .;
    } > flash

    /* Initialised variables: run in "ram", initial values in "flash" behind the code; startup_lpc11xx.cpp copies
     * them from __data_load__. */
    .data : ALIGN(4)
    {
        __data_start__ = .;
        *(.data*)
        . = ALIGN(4);
        __data_end__ = .;
    } > ram AT> flash =0xff
    __data_load__ = LOADADDR(.data);

    /* Zeroed by startup_lpc11xx.cpp. NOLOAD sections keep their load address in "ram" (AT> ram), otherwise ld
     * would place it in "flash" behind .data. */
    .bss (NOLOAD) : ALIGN(4)
    {
        __bss_start__ = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end__ = .;
    } > ram AT> ram

    /* Neither initialised nor zeroed. The section stays in the ELF even when empty (reports of the tools). */
    .noinit (NOLOAD) : ALIGN(4)
    {
        *(.noinit*)
        . = ALIGN(4);
    } > ram AT> ram

    /* RAM above the static variables, from the bottom up: heap, stack reserve, stack top, IAP RAM.
     * The IAP commands use the top 32 bytes of the on-chip RAM (UM10398 Rev. 12.4, 26.4.10 and 26.7). */
    __HeapBase = .;
    PROVIDE(__IapRamSize = 0x20);
    __StackTop = __top_RamLoc8 - __IapRamSize;
    __StackLimit = __StackTop - __StackSize;   /* _sbrk() in libc_stubs.cpp keeps the heap below */
    ASSERT(__HeapBase <= __StackLimit, "Static RAM (.data, .bss, .noinit) reaches the stack reserve")

    /* Vector 7: the boot ROM starts the image only if the words 0 to 7 of the vector table add up to 0
     * (UM10398 Rev. 12.4, 26.3.3). Words 1 to 3 are handler addresses with the Thumb bit, words 4 to 6 are 0. */
    __valid_user_code_checksum = -(__StackTop + (Reset_Handler | 1) + (NMI_Handler | 1) + (HardFault_Handler | 1));

    /* Flash range of the image (code, tables and the initial values of .data), read by the bootloader */
    _image_start = ADDR(.text);
    _image_end = __data_load__ + SIZEOF(.data);
    _image_size = _image_end - ADDR(.text);
}
