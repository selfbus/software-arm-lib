/**
 * Register layout of the LPC111x peripherals (LPC1100XL series, e.g. LPC1115/303)
 *
 * Written from the NXP user manual UM10398 (Rev. 12.4, 22 December 2016). Each block below names the chapter and
 * the table of its register overview; offsets, access, gaps and order of the members follow these tables. Access:
 * R -> __I, W -> __O, R/W -> __IO. Member and type names are the CMSIS names the callers use. Not included: C_CAN
 * (LPC11Cxx only).
 *
 * Shared by the target header LPC11xx.h (vendor/CMSIS_CORE_LPC11xx/inc) and the host emulation
 * (test/sblib/cpu-emu/LPC11xx.h). The file defines no addresses and no instances. It needs the access qualifiers
 * __I, __O and __IO of core_cm0.h and is therefore read by the device headers after core_cm0.h. The interrupt
 * numbers are in lpc11xx_irqn.h.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef __IO
#   error "lpc11xx_registers.h needs __I, __O and __IO of core_cm0.h: include LPC11xx.h instead of this file"
#endif

#ifndef LPC11XX_REGISTERS_H_
#define LPC11XX_REGISTERS_H_

#include <stddef.h>
#include <stdint.h>

// The static_assert lines check the layout at compile time: offset of each member and size of each block. In C++
// static_assert is a keyword. In C it is the C11 keyword _Static_assert, which the assert.h of Newlib names
// static_assert, but not the assert.h of Redlib (MCUXpresso IDE projects); the name is defined here as in C11.
#if !defined(__cplusplus) && !defined(static_assert)
#   define static_assert _Static_assert
#endif

/**
 * SYSCON system configuration, chapter 3, Table 7 (base 0x4004 8000).
 * 0x210..0x22C are reserved in Table 7 and therefore a gap here.
 */
typedef struct
{
    __IO uint32_t SYSMEMREMAP;      // 0x000
    __IO uint32_t PRESETCTRL;       // 0x004
    __IO uint32_t SYSPLLCTRL;       // 0x008
    __I  uint32_t SYSPLLSTAT;       // 0x00C
         uint32_t gap_010[4];
    __IO uint32_t SYSOSCCTRL;       // 0x020
    __IO uint32_t WDTOSCCTRL;       // 0x024
    __IO uint32_t IRCCTRL;          // 0x028
         uint32_t gap_02c;
    __IO uint32_t SYSRSTSTAT;       // 0x030
         uint32_t gap_034[3];
    __IO uint32_t SYSPLLCLKSEL;     // 0x040
    __IO uint32_t SYSPLLCLKUEN;     // 0x044
         uint32_t gap_048[10];
    __IO uint32_t MAINCLKSEL;       // 0x070
    __IO uint32_t MAINCLKUEN;       // 0x074
    __IO uint32_t SYSAHBCLKDIV;     // 0x078
         uint32_t gap_07c;
    __IO uint32_t SYSAHBCLKCTRL;    // 0x080
         uint32_t gap_084[4];
    __IO uint32_t SSP0CLKDIV;       // 0x094
    __IO uint32_t UARTCLKDIV;       // 0x098
    __IO uint32_t SSP1CLKDIV;       // 0x09C
         uint32_t gap_0a0[12];
    __IO uint32_t WDTCLKSEL;        // 0x0D0
    __IO uint32_t WDTCLKUEN;        // 0x0D4
    __IO uint32_t WDTCLKDIV;        // 0x0D8
         uint32_t gap_0dc;
    __IO uint32_t CLKOUTCLKSEL;     // 0x0E0
    __IO uint32_t CLKOUTUEN;        // 0x0E4
    __IO uint32_t CLKOUTDIV;        // 0x0E8, CLKOUTCLKDIV in the manual
         uint32_t gap_0ec[5];
    __I  uint32_t PIOPORCAP0;       // 0x100
    __I  uint32_t PIOPORCAP1;       // 0x104
         uint32_t gap_108[18];
    __IO uint32_t BODCTRL;          // 0x150
    __IO uint32_t SYSTCKCAL;        // 0x154
         uint32_t gap_158[6];
    __IO uint32_t IRQLATENCY;       // 0x170
    __IO uint32_t NMISRC;           // 0x174
         uint32_t gap_178[34];
    __IO uint32_t STARTAPRP0;       // 0x200
    __IO uint32_t STARTERP0;        // 0x204
    __O  uint32_t STARTRSRP0CLR;    // 0x208
    __I  uint32_t STARTSRP0;        // 0x20C
         uint32_t gap_210[8];
    __IO uint32_t PDSLEEPCFG;       // 0x230
    __IO uint32_t PDAWAKECFG;       // 0x234
    __IO uint32_t PDRUNCFG;         // 0x238
         uint32_t gap_23c[110];
    __I  uint32_t DEVICE_ID;        // 0x3F4
} LPC_SYSCON_TypeDef;

static_assert(offsetof(LPC_SYSCON_TypeDef, SYSMEMREMAP) == 0x000, "LPC_SYSCON_TypeDef.SYSMEMREMAP");
static_assert(offsetof(LPC_SYSCON_TypeDef, PRESETCTRL) == 0x004, "LPC_SYSCON_TypeDef.PRESETCTRL");
static_assert(offsetof(LPC_SYSCON_TypeDef, SYSPLLCTRL) == 0x008, "LPC_SYSCON_TypeDef.SYSPLLCTRL");
static_assert(offsetof(LPC_SYSCON_TypeDef, SYSPLLSTAT) == 0x00C, "LPC_SYSCON_TypeDef.SYSPLLSTAT");
static_assert(offsetof(LPC_SYSCON_TypeDef, SYSOSCCTRL) == 0x020, "LPC_SYSCON_TypeDef.SYSOSCCTRL");
static_assert(offsetof(LPC_SYSCON_TypeDef, WDTOSCCTRL) == 0x024, "LPC_SYSCON_TypeDef.WDTOSCCTRL");
static_assert(offsetof(LPC_SYSCON_TypeDef, IRCCTRL) == 0x028, "LPC_SYSCON_TypeDef.IRCCTRL");
static_assert(offsetof(LPC_SYSCON_TypeDef, SYSRSTSTAT) == 0x030, "LPC_SYSCON_TypeDef.SYSRSTSTAT");
static_assert(offsetof(LPC_SYSCON_TypeDef, SYSPLLCLKSEL) == 0x040, "LPC_SYSCON_TypeDef.SYSPLLCLKSEL");
static_assert(offsetof(LPC_SYSCON_TypeDef, SYSPLLCLKUEN) == 0x044, "LPC_SYSCON_TypeDef.SYSPLLCLKUEN");
static_assert(offsetof(LPC_SYSCON_TypeDef, MAINCLKSEL) == 0x070, "LPC_SYSCON_TypeDef.MAINCLKSEL");
static_assert(offsetof(LPC_SYSCON_TypeDef, MAINCLKUEN) == 0x074, "LPC_SYSCON_TypeDef.MAINCLKUEN");
static_assert(offsetof(LPC_SYSCON_TypeDef, SYSAHBCLKDIV) == 0x078, "LPC_SYSCON_TypeDef.SYSAHBCLKDIV");
static_assert(offsetof(LPC_SYSCON_TypeDef, SYSAHBCLKCTRL) == 0x080, "LPC_SYSCON_TypeDef.SYSAHBCLKCTRL");
static_assert(offsetof(LPC_SYSCON_TypeDef, SSP0CLKDIV) == 0x094, "LPC_SYSCON_TypeDef.SSP0CLKDIV");
static_assert(offsetof(LPC_SYSCON_TypeDef, UARTCLKDIV) == 0x098, "LPC_SYSCON_TypeDef.UARTCLKDIV");
static_assert(offsetof(LPC_SYSCON_TypeDef, SSP1CLKDIV) == 0x09C, "LPC_SYSCON_TypeDef.SSP1CLKDIV");
static_assert(offsetof(LPC_SYSCON_TypeDef, WDTCLKSEL) == 0x0D0, "LPC_SYSCON_TypeDef.WDTCLKSEL");
static_assert(offsetof(LPC_SYSCON_TypeDef, WDTCLKUEN) == 0x0D4, "LPC_SYSCON_TypeDef.WDTCLKUEN");
static_assert(offsetof(LPC_SYSCON_TypeDef, WDTCLKDIV) == 0x0D8, "LPC_SYSCON_TypeDef.WDTCLKDIV");
static_assert(offsetof(LPC_SYSCON_TypeDef, CLKOUTCLKSEL) == 0x0E0, "LPC_SYSCON_TypeDef.CLKOUTCLKSEL");
static_assert(offsetof(LPC_SYSCON_TypeDef, CLKOUTUEN) == 0x0E4, "LPC_SYSCON_TypeDef.CLKOUTUEN");
static_assert(offsetof(LPC_SYSCON_TypeDef, CLKOUTDIV) == 0x0E8, "LPC_SYSCON_TypeDef.CLKOUTDIV");
static_assert(offsetof(LPC_SYSCON_TypeDef, PIOPORCAP0) == 0x100, "LPC_SYSCON_TypeDef.PIOPORCAP0");
static_assert(offsetof(LPC_SYSCON_TypeDef, PIOPORCAP1) == 0x104, "LPC_SYSCON_TypeDef.PIOPORCAP1");
static_assert(offsetof(LPC_SYSCON_TypeDef, BODCTRL) == 0x150, "LPC_SYSCON_TypeDef.BODCTRL");
static_assert(offsetof(LPC_SYSCON_TypeDef, SYSTCKCAL) == 0x154, "LPC_SYSCON_TypeDef.SYSTCKCAL");
static_assert(offsetof(LPC_SYSCON_TypeDef, IRQLATENCY) == 0x170, "LPC_SYSCON_TypeDef.IRQLATENCY");
static_assert(offsetof(LPC_SYSCON_TypeDef, NMISRC) == 0x174, "LPC_SYSCON_TypeDef.NMISRC");
static_assert(offsetof(LPC_SYSCON_TypeDef, STARTAPRP0) == 0x200, "LPC_SYSCON_TypeDef.STARTAPRP0");
static_assert(offsetof(LPC_SYSCON_TypeDef, STARTERP0) == 0x204, "LPC_SYSCON_TypeDef.STARTERP0");
static_assert(offsetof(LPC_SYSCON_TypeDef, STARTRSRP0CLR) == 0x208, "LPC_SYSCON_TypeDef.STARTRSRP0CLR");
static_assert(offsetof(LPC_SYSCON_TypeDef, STARTSRP0) == 0x20C, "LPC_SYSCON_TypeDef.STARTSRP0");
static_assert(offsetof(LPC_SYSCON_TypeDef, PDSLEEPCFG) == 0x230, "LPC_SYSCON_TypeDef.PDSLEEPCFG");
static_assert(offsetof(LPC_SYSCON_TypeDef, PDAWAKECFG) == 0x234, "LPC_SYSCON_TypeDef.PDAWAKECFG");
static_assert(offsetof(LPC_SYSCON_TypeDef, PDRUNCFG) == 0x238, "LPC_SYSCON_TypeDef.PDRUNCFG");
static_assert(offsetof(LPC_SYSCON_TypeDef, DEVICE_ID) == 0x3F4, "LPC_SYSCON_TypeDef.DEVICE_ID");
static_assert(sizeof(LPC_SYSCON_TypeDef) == 0x3F8, "size of LPC_SYSCON_TypeDef");

/**
 * PMU power management unit, chapter 4, Table 49 (base 0x4003 8000).
 */
typedef struct
{
    __IO uint32_t PCON;             // 0x000
    __IO uint32_t GPREG0;           // 0x004
    __IO uint32_t GPREG1;           // 0x008
    __IO uint32_t GPREG2;           // 0x00C
    __IO uint32_t GPREG3;           // 0x010
    __IO uint32_t GPREG4;           // 0x014
} LPC_PMU_TypeDef;

static_assert(offsetof(LPC_PMU_TypeDef, PCON) == 0x000, "LPC_PMU_TypeDef.PCON");
static_assert(offsetof(LPC_PMU_TypeDef, GPREG0) == 0x004, "LPC_PMU_TypeDef.GPREG0");
static_assert(offsetof(LPC_PMU_TypeDef, GPREG1) == 0x008, "LPC_PMU_TypeDef.GPREG1");
static_assert(offsetof(LPC_PMU_TypeDef, GPREG2) == 0x00C, "LPC_PMU_TypeDef.GPREG2");
static_assert(offsetof(LPC_PMU_TypeDef, GPREG3) == 0x010, "LPC_PMU_TypeDef.GPREG3");
static_assert(offsetof(LPC_PMU_TypeDef, GPREG4) == 0x014, "LPC_PMU_TypeDef.GPREG4");
static_assert(sizeof(LPC_PMU_TypeDef) == 0x018, "size of LPC_PMU_TypeDef");

/**
 * IOCON pin configuration of the LPC1100XL series, chapter 8, Table 104 (base 0x4004 4000).
 * The order is the register order of the manual, not the pin order. The reserved word at 0x004 keeps the name
 * RESERVED0 as an array of one word: platform.cpp takes its offset for the pins that port 3 does not have, and the
 * host tests compare against RESERVED0[0].
 */
typedef struct
{
    __IO uint32_t PIO2_6;           // 0x000
         uint32_t RESERVED0[1];     // 0x004 reserved
    __IO uint32_t PIO2_0;           // 0x008
    __IO uint32_t RESET_PIO0_0;     // 0x00C
    __IO uint32_t PIO0_1;           // 0x010
    __IO uint32_t PIO1_8;           // 0x014
    __IO uint32_t SSEL1_LOC;        // 0x018
    __IO uint32_t PIO0_2;           // 0x01C
    __IO uint32_t PIO2_7;           // 0x020
    __IO uint32_t PIO2_8;           // 0x024
    __IO uint32_t PIO2_1;           // 0x028
    __IO uint32_t PIO0_3;           // 0x02C
    __IO uint32_t PIO0_4;           // 0x030
    __IO uint32_t PIO0_5;           // 0x034
    __IO uint32_t PIO1_9;           // 0x038
    __IO uint32_t PIO3_4;           // 0x03C
    __IO uint32_t PIO2_4;           // 0x040
    __IO uint32_t PIO2_5;           // 0x044
    __IO uint32_t PIO3_5;           // 0x048
    __IO uint32_t PIO0_6;           // 0x04C
    __IO uint32_t PIO0_7;           // 0x050
    __IO uint32_t PIO2_9;           // 0x054
    __IO uint32_t PIO2_10;          // 0x058
    __IO uint32_t PIO2_2;           // 0x05C
    __IO uint32_t PIO0_8;           // 0x060
    __IO uint32_t PIO0_9;           // 0x064
    __IO uint32_t SWCLK_PIO0_10;    // 0x068
    __IO uint32_t PIO1_10;          // 0x06C
    __IO uint32_t PIO2_11;          // 0x070
    __IO uint32_t R_PIO0_11;        // 0x074
    __IO uint32_t R_PIO1_0;         // 0x078
    __IO uint32_t R_PIO1_1;         // 0x07C
    __IO uint32_t R_PIO1_2;         // 0x080
    __IO uint32_t PIO3_0;           // 0x084
    __IO uint32_t PIO3_1;           // 0x088
    __IO uint32_t PIO2_3;           // 0x08C
    __IO uint32_t SWDIO_PIO1_3;     // 0x090
    __IO uint32_t PIO1_4;           // 0x094
    __IO uint32_t PIO1_11;          // 0x098
    __IO uint32_t PIO3_2;           // 0x09C
    __IO uint32_t PIO1_5;           // 0x0A0
    __IO uint32_t PIO1_6;           // 0x0A4
    __IO uint32_t PIO1_7;           // 0x0A8
    __IO uint32_t PIO3_3;           // 0x0AC
    __IO uint32_t SCK_LOC;          // 0x0B0, SCK0_LOC in the manual
    __IO uint32_t DSR_LOC;          // 0x0B4
    __IO uint32_t DCD_LOC;          // 0x0B8
    __IO uint32_t RI_LOC;           // 0x0BC
    __IO uint32_t CT16B0_CAP0_LOC;  // 0x0C0
    __IO uint32_t SCK1_LOC;         // 0x0C4
    __IO uint32_t MISO1_LOC;        // 0x0C8
    __IO uint32_t MOSI1_LOC;        // 0x0CC
    __IO uint32_t CT32B0_CAP0_LOC;  // 0x0D0
    __IO uint32_t RXD_LOC;          // 0x0D4
} LPC_IOCON_TypeDef;

static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_6) == 0x000, "LPC_IOCON_TypeDef.PIO2_6");
static_assert(offsetof(LPC_IOCON_TypeDef, RESERVED0) == 0x004, "LPC_IOCON_TypeDef.RESERVED0");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_0) == 0x008, "LPC_IOCON_TypeDef.PIO2_0");
static_assert(offsetof(LPC_IOCON_TypeDef, RESET_PIO0_0) == 0x00C, "LPC_IOCON_TypeDef.RESET_PIO0_0");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO0_1) == 0x010, "LPC_IOCON_TypeDef.PIO0_1");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO1_8) == 0x014, "LPC_IOCON_TypeDef.PIO1_8");
static_assert(offsetof(LPC_IOCON_TypeDef, SSEL1_LOC) == 0x018, "LPC_IOCON_TypeDef.SSEL1_LOC");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO0_2) == 0x01C, "LPC_IOCON_TypeDef.PIO0_2");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_7) == 0x020, "LPC_IOCON_TypeDef.PIO2_7");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_8) == 0x024, "LPC_IOCON_TypeDef.PIO2_8");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_1) == 0x028, "LPC_IOCON_TypeDef.PIO2_1");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO0_3) == 0x02C, "LPC_IOCON_TypeDef.PIO0_3");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO0_4) == 0x030, "LPC_IOCON_TypeDef.PIO0_4");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO0_5) == 0x034, "LPC_IOCON_TypeDef.PIO0_5");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO1_9) == 0x038, "LPC_IOCON_TypeDef.PIO1_9");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO3_4) == 0x03C, "LPC_IOCON_TypeDef.PIO3_4");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_4) == 0x040, "LPC_IOCON_TypeDef.PIO2_4");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_5) == 0x044, "LPC_IOCON_TypeDef.PIO2_5");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO3_5) == 0x048, "LPC_IOCON_TypeDef.PIO3_5");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO0_6) == 0x04C, "LPC_IOCON_TypeDef.PIO0_6");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO0_7) == 0x050, "LPC_IOCON_TypeDef.PIO0_7");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_9) == 0x054, "LPC_IOCON_TypeDef.PIO2_9");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_10) == 0x058, "LPC_IOCON_TypeDef.PIO2_10");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_2) == 0x05C, "LPC_IOCON_TypeDef.PIO2_2");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO0_8) == 0x060, "LPC_IOCON_TypeDef.PIO0_8");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO0_9) == 0x064, "LPC_IOCON_TypeDef.PIO0_9");
static_assert(offsetof(LPC_IOCON_TypeDef, SWCLK_PIO0_10) == 0x068, "LPC_IOCON_TypeDef.SWCLK_PIO0_10");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO1_10) == 0x06C, "LPC_IOCON_TypeDef.PIO1_10");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_11) == 0x070, "LPC_IOCON_TypeDef.PIO2_11");
static_assert(offsetof(LPC_IOCON_TypeDef, R_PIO0_11) == 0x074, "LPC_IOCON_TypeDef.R_PIO0_11");
static_assert(offsetof(LPC_IOCON_TypeDef, R_PIO1_0) == 0x078, "LPC_IOCON_TypeDef.R_PIO1_0");
static_assert(offsetof(LPC_IOCON_TypeDef, R_PIO1_1) == 0x07C, "LPC_IOCON_TypeDef.R_PIO1_1");
static_assert(offsetof(LPC_IOCON_TypeDef, R_PIO1_2) == 0x080, "LPC_IOCON_TypeDef.R_PIO1_2");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO3_0) == 0x084, "LPC_IOCON_TypeDef.PIO3_0");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO3_1) == 0x088, "LPC_IOCON_TypeDef.PIO3_1");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO2_3) == 0x08C, "LPC_IOCON_TypeDef.PIO2_3");
static_assert(offsetof(LPC_IOCON_TypeDef, SWDIO_PIO1_3) == 0x090, "LPC_IOCON_TypeDef.SWDIO_PIO1_3");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO1_4) == 0x094, "LPC_IOCON_TypeDef.PIO1_4");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO1_11) == 0x098, "LPC_IOCON_TypeDef.PIO1_11");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO3_2) == 0x09C, "LPC_IOCON_TypeDef.PIO3_2");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO1_5) == 0x0A0, "LPC_IOCON_TypeDef.PIO1_5");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO1_6) == 0x0A4, "LPC_IOCON_TypeDef.PIO1_6");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO1_7) == 0x0A8, "LPC_IOCON_TypeDef.PIO1_7");
static_assert(offsetof(LPC_IOCON_TypeDef, PIO3_3) == 0x0AC, "LPC_IOCON_TypeDef.PIO3_3");
static_assert(offsetof(LPC_IOCON_TypeDef, SCK_LOC) == 0x0B0, "LPC_IOCON_TypeDef.SCK_LOC");
static_assert(offsetof(LPC_IOCON_TypeDef, DSR_LOC) == 0x0B4, "LPC_IOCON_TypeDef.DSR_LOC");
static_assert(offsetof(LPC_IOCON_TypeDef, DCD_LOC) == 0x0B8, "LPC_IOCON_TypeDef.DCD_LOC");
static_assert(offsetof(LPC_IOCON_TypeDef, RI_LOC) == 0x0BC, "LPC_IOCON_TypeDef.RI_LOC");
static_assert(offsetof(LPC_IOCON_TypeDef, CT16B0_CAP0_LOC) == 0x0C0, "LPC_IOCON_TypeDef.CT16B0_CAP0_LOC");
static_assert(offsetof(LPC_IOCON_TypeDef, SCK1_LOC) == 0x0C4, "LPC_IOCON_TypeDef.SCK1_LOC");
static_assert(offsetof(LPC_IOCON_TypeDef, MISO1_LOC) == 0x0C8, "LPC_IOCON_TypeDef.MISO1_LOC");
static_assert(offsetof(LPC_IOCON_TypeDef, MOSI1_LOC) == 0x0CC, "LPC_IOCON_TypeDef.MOSI1_LOC");
static_assert(offsetof(LPC_IOCON_TypeDef, CT32B0_CAP0_LOC) == 0x0D0, "LPC_IOCON_TypeDef.CT32B0_CAP0_LOC");
static_assert(offsetof(LPC_IOCON_TypeDef, RXD_LOC) == 0x0D4, "LPC_IOCON_TypeDef.RXD_LOC");
static_assert(sizeof(LPC_IOCON_TypeDef) == 0x0D8, "size of LPC_IOCON_TypeDef");

/**
 * GPIO port n, chapter 12, Table 173 (port n at 0x5000 0000 + n * 0x1 0000).
 * GPIOnDATA 0x0000..0x3FF8: address bits 13:2 mask the pins that a read or write affects, so word i of
 * MASKED_ACCESS reaches the pins set in i. Word 0x3FFC (all pins) is DATA.
 */
typedef struct
{
    union
    {
        __IO uint32_t MASKED_ACCESS[0x1000];     // 0x0000..0x3FFC
        __extension__ struct
        {
                 uint32_t gap_0000[0xFFF];
            __IO uint32_t DATA;                 // 0x3FFC
        };
    };
         uint32_t gap_4000[0x1000];             // 0x4000..0x7FFC
    __IO uint32_t DIR;                          // 0x8000
    __IO uint32_t IS;                           // 0x8004
    __IO uint32_t IBE;                          // 0x8008
    __IO uint32_t IEV;                          // 0x800C
    __IO uint32_t IE;                           // 0x8010
    __I  uint32_t RIS;                          // 0x8014
    __I  uint32_t MIS;                          // 0x8018
    __O  uint32_t IC;                           // 0x801C
} LPC_GPIO_TypeDef;

static_assert(offsetof(LPC_GPIO_TypeDef, MASKED_ACCESS) == 0x0000, "LPC_GPIO_TypeDef.MASKED_ACCESS");
static_assert(offsetof(LPC_GPIO_TypeDef, DATA) == 0x3FFC, "LPC_GPIO_TypeDef.DATA");
static_assert(offsetof(LPC_GPIO_TypeDef, DIR) == 0x8000, "LPC_GPIO_TypeDef.DIR");
static_assert(offsetof(LPC_GPIO_TypeDef, IS) == 0x8004, "LPC_GPIO_TypeDef.IS");
static_assert(offsetof(LPC_GPIO_TypeDef, IBE) == 0x8008, "LPC_GPIO_TypeDef.IBE");
static_assert(offsetof(LPC_GPIO_TypeDef, IEV) == 0x800C, "LPC_GPIO_TypeDef.IEV");
static_assert(offsetof(LPC_GPIO_TypeDef, IE) == 0x8010, "LPC_GPIO_TypeDef.IE");
static_assert(offsetof(LPC_GPIO_TypeDef, RIS) == 0x8014, "LPC_GPIO_TypeDef.RIS");
static_assert(offsetof(LPC_GPIO_TypeDef, MIS) == 0x8018, "LPC_GPIO_TypeDef.MIS");
static_assert(offsetof(LPC_GPIO_TypeDef, IC) == 0x801C, "LPC_GPIO_TypeDef.IC");
static_assert(sizeof(LPC_GPIO_TypeDef) == 0x8020, "size of LPC_GPIO_TypeDef");

/**
 * UART, chapter 13, Table 184 (base 0x4000 8000).
 * 0x000 and 0x004 select the divisor latch while LCR bit DLAB is 1. 0x058 is not described in the manual;
 * it stays a gap so that the block keeps its size 0x5C.
 */
typedef struct
{
    union
    {
        __I  uint32_t RBR;          // 0x000 read, DLAB = 0
        __O  uint32_t THR;          // 0x000 write, DLAB = 0
        __IO uint32_t DLL;          // 0x000 DLAB = 1
    };
    union
    {
        __IO uint32_t DLM;          // 0x004 DLAB = 1
        __IO uint32_t IER;          // 0x004 DLAB = 0
    };
    union
    {
        __I  uint32_t IIR;          // 0x008 read
        __O  uint32_t FCR;          // 0x008 write
    };
    __IO uint32_t LCR;              // 0x00C
    __IO uint32_t MCR;              // 0x010
    __I  uint32_t LSR;              // 0x014
    __I  uint32_t MSR;              // 0x018
    __IO uint32_t SCR;              // 0x01C
    __IO uint32_t ACR;              // 0x020
         uint32_t gap_024;
    __IO uint32_t FDR;              // 0x028
         uint32_t gap_02c;
    __IO uint32_t TER;              // 0x030
         uint32_t gap_034[6];
    __IO uint32_t RS485CTRL;        // 0x04C
    __IO uint32_t ADRMATCH;         // 0x050, RS485ADRMATCH in the manual
    __IO uint32_t RS485DLY;         // 0x054
         uint32_t gap_058;
} LPC_UART_TypeDef;

static_assert(offsetof(LPC_UART_TypeDef, RBR) == 0x000, "LPC_UART_TypeDef.RBR");
static_assert(offsetof(LPC_UART_TypeDef, THR) == 0x000, "LPC_UART_TypeDef.THR");
static_assert(offsetof(LPC_UART_TypeDef, DLL) == 0x000, "LPC_UART_TypeDef.DLL");
static_assert(offsetof(LPC_UART_TypeDef, DLM) == 0x004, "LPC_UART_TypeDef.DLM");
static_assert(offsetof(LPC_UART_TypeDef, IER) == 0x004, "LPC_UART_TypeDef.IER");
static_assert(offsetof(LPC_UART_TypeDef, IIR) == 0x008, "LPC_UART_TypeDef.IIR");
static_assert(offsetof(LPC_UART_TypeDef, FCR) == 0x008, "LPC_UART_TypeDef.FCR");
static_assert(offsetof(LPC_UART_TypeDef, LCR) == 0x00C, "LPC_UART_TypeDef.LCR");
static_assert(offsetof(LPC_UART_TypeDef, MCR) == 0x010, "LPC_UART_TypeDef.MCR");
static_assert(offsetof(LPC_UART_TypeDef, LSR) == 0x014, "LPC_UART_TypeDef.LSR");
static_assert(offsetof(LPC_UART_TypeDef, MSR) == 0x018, "LPC_UART_TypeDef.MSR");
static_assert(offsetof(LPC_UART_TypeDef, SCR) == 0x01C, "LPC_UART_TypeDef.SCR");
static_assert(offsetof(LPC_UART_TypeDef, ACR) == 0x020, "LPC_UART_TypeDef.ACR");
static_assert(offsetof(LPC_UART_TypeDef, FDR) == 0x028, "LPC_UART_TypeDef.FDR");
static_assert(offsetof(LPC_UART_TypeDef, TER) == 0x030, "LPC_UART_TypeDef.TER");
static_assert(offsetof(LPC_UART_TypeDef, RS485CTRL) == 0x04C, "LPC_UART_TypeDef.RS485CTRL");
static_assert(offsetof(LPC_UART_TypeDef, ADRMATCH) == 0x050, "LPC_UART_TypeDef.ADRMATCH");
static_assert(offsetof(LPC_UART_TypeDef, RS485DLY) == 0x054, "LPC_UART_TypeDef.RS485DLY");
static_assert(sizeof(LPC_UART_TypeDef) == 0x05C, "size of LPC_UART_TypeDef");

/**
 * SPI0/1 with SSP, chapter 14, Table 207 (SPI0, base 0x4004 0000) and Table 208 (SPI1, base 0x4005 8000).
 */
typedef struct
{
    __IO uint32_t CR0;              // 0x000
    __IO uint32_t CR1;              // 0x004
    __IO uint32_t DR;               // 0x008
    __I  uint32_t SR;               // 0x00C
    __IO uint32_t CPSR;             // 0x010
    __IO uint32_t IMSC;             // 0x014
    __I  uint32_t RIS;              // 0x018
    __I  uint32_t MIS;              // 0x01C
    __O  uint32_t ICR;              // 0x020
} LPC_SSP_TypeDef;

static_assert(offsetof(LPC_SSP_TypeDef, CR0) == 0x000, "LPC_SSP_TypeDef.CR0");
static_assert(offsetof(LPC_SSP_TypeDef, CR1) == 0x004, "LPC_SSP_TypeDef.CR1");
static_assert(offsetof(LPC_SSP_TypeDef, DR) == 0x008, "LPC_SSP_TypeDef.DR");
static_assert(offsetof(LPC_SSP_TypeDef, SR) == 0x00C, "LPC_SSP_TypeDef.SR");
static_assert(offsetof(LPC_SSP_TypeDef, CPSR) == 0x010, "LPC_SSP_TypeDef.CPSR");
static_assert(offsetof(LPC_SSP_TypeDef, IMSC) == 0x014, "LPC_SSP_TypeDef.IMSC");
static_assert(offsetof(LPC_SSP_TypeDef, RIS) == 0x018, "LPC_SSP_TypeDef.RIS");
static_assert(offsetof(LPC_SSP_TypeDef, MIS) == 0x01C, "LPC_SSP_TypeDef.MIS");
static_assert(offsetof(LPC_SSP_TypeDef, ICR) == 0x020, "LPC_SSP_TypeDef.ICR");
static_assert(sizeof(LPC_SSP_TypeDef) == 0x024, "size of LPC_SSP_TypeDef");

/**
 * I2C-bus controller, chapter 15, Table 219 (base 0x4000 0000).
 */
typedef struct
{
    __IO uint32_t CONSET;           // 0x000
    __I  uint32_t STAT;             // 0x004
    __IO uint32_t DAT;              // 0x008
    __IO uint32_t ADR0;             // 0x00C
    __IO uint32_t SCLH;             // 0x010
    __IO uint32_t SCLL;             // 0x014
    __O  uint32_t CONCLR;           // 0x018
    __IO uint32_t MMCTRL;           // 0x01C
    __IO uint32_t ADR1;             // 0x020
    __IO uint32_t ADR2;             // 0x024
    __IO uint32_t ADR3;             // 0x028
    __I  uint32_t DATA_BUFFER;      // 0x02C
    __IO uint32_t MASK0;            // 0x030
    __IO uint32_t MASK1;            // 0x034
    __IO uint32_t MASK2;            // 0x038
    __IO uint32_t MASK3;            // 0x03C
} LPC_I2C_TypeDef;

static_assert(offsetof(LPC_I2C_TypeDef, CONSET) == 0x000, "LPC_I2C_TypeDef.CONSET");
static_assert(offsetof(LPC_I2C_TypeDef, STAT) == 0x004, "LPC_I2C_TypeDef.STAT");
static_assert(offsetof(LPC_I2C_TypeDef, DAT) == 0x008, "LPC_I2C_TypeDef.DAT");
static_assert(offsetof(LPC_I2C_TypeDef, ADR0) == 0x00C, "LPC_I2C_TypeDef.ADR0");
static_assert(offsetof(LPC_I2C_TypeDef, SCLH) == 0x010, "LPC_I2C_TypeDef.SCLH");
static_assert(offsetof(LPC_I2C_TypeDef, SCLL) == 0x014, "LPC_I2C_TypeDef.SCLL");
static_assert(offsetof(LPC_I2C_TypeDef, CONCLR) == 0x018, "LPC_I2C_TypeDef.CONCLR");
static_assert(offsetof(LPC_I2C_TypeDef, MMCTRL) == 0x01C, "LPC_I2C_TypeDef.MMCTRL");
static_assert(offsetof(LPC_I2C_TypeDef, ADR1) == 0x020, "LPC_I2C_TypeDef.ADR1");
static_assert(offsetof(LPC_I2C_TypeDef, ADR2) == 0x024, "LPC_I2C_TypeDef.ADR2");
static_assert(offsetof(LPC_I2C_TypeDef, ADR3) == 0x028, "LPC_I2C_TypeDef.ADR3");
static_assert(offsetof(LPC_I2C_TypeDef, DATA_BUFFER) == 0x02C, "LPC_I2C_TypeDef.DATA_BUFFER");
static_assert(offsetof(LPC_I2C_TypeDef, MASK0) == 0x030, "LPC_I2C_TypeDef.MASK0");
static_assert(offsetof(LPC_I2C_TypeDef, MASK1) == 0x034, "LPC_I2C_TypeDef.MASK1");
static_assert(offsetof(LPC_I2C_TypeDef, MASK2) == 0x038, "LPC_I2C_TypeDef.MASK2");
static_assert(offsetof(LPC_I2C_TypeDef, MASK3) == 0x03C, "LPC_I2C_TypeDef.MASK3");
static_assert(sizeof(LPC_I2C_TypeDef) == 0x040, "size of LPC_I2C_TypeDef");

/**
 * 16-bit and 32-bit counter/timers of the LPC1100XL series, same layout for all four:
 * CT16B0/1 chapter 19, Table 296/297 (base 0x4000 C000, 0x4001 0000),
 * CT32B0/1 chapter 21, Table 328/329 (base 0x4001 4000, 0x4001 8000).
 * MR0..MR3 and CR0..CR1 are consecutive words; the timer code indexes them from MR0 and CR0.
 */
typedef struct
{
    __IO uint32_t IR;               // 0x000
    __IO uint32_t TCR;              // 0x004
    __IO uint32_t TC;               // 0x008
    __IO uint32_t PR;               // 0x00C
    __IO uint32_t PC;               // 0x010
    __IO uint32_t MCR;              // 0x014
    __IO uint32_t MR0;              // 0x018
    __IO uint32_t MR1;              // 0x01C
    __IO uint32_t MR2;              // 0x020
    __IO uint32_t MR3;              // 0x024
    __IO uint32_t CCR;              // 0x028
    __I  uint32_t CR0;              // 0x02C
    __I  uint32_t CR1;              // 0x030
         uint32_t gap_034[2];
    __IO uint32_t EMR;              // 0x03C
         uint32_t gap_040[12];
    __IO uint32_t CTCR;             // 0x070
    __IO uint32_t PWMC;             // 0x074
} LPC_TMR_TypeDef;

static_assert(offsetof(LPC_TMR_TypeDef, IR) == 0x000, "LPC_TMR_TypeDef.IR");
static_assert(offsetof(LPC_TMR_TypeDef, TCR) == 0x004, "LPC_TMR_TypeDef.TCR");
static_assert(offsetof(LPC_TMR_TypeDef, TC) == 0x008, "LPC_TMR_TypeDef.TC");
static_assert(offsetof(LPC_TMR_TypeDef, PR) == 0x00C, "LPC_TMR_TypeDef.PR");
static_assert(offsetof(LPC_TMR_TypeDef, PC) == 0x010, "LPC_TMR_TypeDef.PC");
static_assert(offsetof(LPC_TMR_TypeDef, MCR) == 0x014, "LPC_TMR_TypeDef.MCR");
static_assert(offsetof(LPC_TMR_TypeDef, MR0) == 0x018, "LPC_TMR_TypeDef.MR0");
static_assert(offsetof(LPC_TMR_TypeDef, MR1) == 0x01C, "LPC_TMR_TypeDef.MR1");
static_assert(offsetof(LPC_TMR_TypeDef, MR2) == 0x020, "LPC_TMR_TypeDef.MR2");
static_assert(offsetof(LPC_TMR_TypeDef, MR3) == 0x024, "LPC_TMR_TypeDef.MR3");
static_assert(offsetof(LPC_TMR_TypeDef, CCR) == 0x028, "LPC_TMR_TypeDef.CCR");
static_assert(offsetof(LPC_TMR_TypeDef, CR0) == 0x02C, "LPC_TMR_TypeDef.CR0");
static_assert(offsetof(LPC_TMR_TypeDef, CR1) == 0x030, "LPC_TMR_TypeDef.CR1");
static_assert(offsetof(LPC_TMR_TypeDef, EMR) == 0x03C, "LPC_TMR_TypeDef.EMR");
static_assert(offsetof(LPC_TMR_TypeDef, CTCR) == 0x070, "LPC_TMR_TypeDef.CTCR");
static_assert(offsetof(LPC_TMR_TypeDef, PWMC) == 0x074, "LPC_TMR_TypeDef.PWMC");
static_assert(sizeof(LPC_TMR_TypeDef) == 0x078, "size of LPC_TMR_TypeDef");

/**
 * Windowed watchdog timer (LPC1100L/XL), chapter 22, Table 343 (base 0x4000 4000).
 */
typedef struct
{
    __IO uint32_t MOD;              // 0x000 WDMOD
    __IO uint32_t TC;               // 0x004 WDTC
    __O  uint32_t FEED;             // 0x008 WDFEED
    __I  uint32_t TV;               // 0x00C WDTV
         uint32_t gap_010;
    __IO uint32_t WARNINT;          // 0x014 WDWARNINT
    __IO uint32_t WINDOW;           // 0x018 WDWINDOW
} LPC_WDT_TypeDef;

static_assert(offsetof(LPC_WDT_TypeDef, MOD) == 0x000, "LPC_WDT_TypeDef.MOD");
static_assert(offsetof(LPC_WDT_TypeDef, TC) == 0x004, "LPC_WDT_TypeDef.TC");
static_assert(offsetof(LPC_WDT_TypeDef, FEED) == 0x008, "LPC_WDT_TypeDef.FEED");
static_assert(offsetof(LPC_WDT_TypeDef, TV) == 0x00C, "LPC_WDT_TypeDef.TV");
static_assert(offsetof(LPC_WDT_TypeDef, WARNINT) == 0x014, "LPC_WDT_TypeDef.WARNINT");
static_assert(offsetof(LPC_WDT_TypeDef, WINDOW) == 0x018, "LPC_WDT_TypeDef.WINDOW");
static_assert(sizeof(LPC_WDT_TypeDef) == 0x01C, "size of LPC_WDT_TypeDef");

/**
 * A/D converter, chapter 25, Table 363 (base 0x4001 C000). DR[n] is AD0DRn.
 */
typedef struct
{
    __IO uint32_t CR;               // 0x000
    __IO uint32_t GDR;              // 0x004
         uint32_t gap_008;
    __IO uint32_t INTEN;            // 0x00C
    __IO uint32_t DR[8];            // 0x010..0x02C
    __I  uint32_t STAT;             // 0x030
} LPC_ADC_TypeDef;

static_assert(offsetof(LPC_ADC_TypeDef, CR) == 0x000, "LPC_ADC_TypeDef.CR");
static_assert(offsetof(LPC_ADC_TypeDef, GDR) == 0x004, "LPC_ADC_TypeDef.GDR");
static_assert(offsetof(LPC_ADC_TypeDef, INTEN) == 0x00C, "LPC_ADC_TypeDef.INTEN");
static_assert(offsetof(LPC_ADC_TypeDef, DR) == 0x010, "LPC_ADC_TypeDef.DR");
static_assert(offsetof(LPC_ADC_TypeDef, STAT) == 0x030, "LPC_ADC_TypeDef.STAT");
static_assert(sizeof(LPC_ADC_TypeDef) == 0x034, "size of LPC_ADC_TypeDef");

/**
 * Flash memory controller, chapter 26, Table 409 (base 0x4003 C000); FLASHCFG at 0x010 from chapter 3, Table 48
 * (and Table 408).
 */
typedef struct
{
         uint32_t gap_000[4];
    __IO uint32_t FLASHCFG;         // 0x010
         uint32_t gap_014[3];
    __IO uint32_t FMSSTART;         // 0x020
    __IO uint32_t FMSSTOP;          // 0x024
         uint32_t gap_028;
    __I  uint32_t FMSW0;            // 0x02C
    __I  uint32_t FMSW1;            // 0x030
    __I  uint32_t FMSW2;            // 0x034
    __I  uint32_t FMSW3;            // 0x038
         uint32_t gap_03c[1001];
    __I  uint32_t FMSTAT;           // 0xFE0
         uint32_t gap_fe4;
    __O  uint32_t FMSTATCLR;        // 0xFE8
} LPC_FLASHCTRL_Type;

static_assert(offsetof(LPC_FLASHCTRL_Type, FLASHCFG) == 0x010, "LPC_FLASHCTRL_Type.FLASHCFG");
static_assert(offsetof(LPC_FLASHCTRL_Type, FMSSTART) == 0x020, "LPC_FLASHCTRL_Type.FMSSTART");
static_assert(offsetof(LPC_FLASHCTRL_Type, FMSSTOP) == 0x024, "LPC_FLASHCTRL_Type.FMSSTOP");
static_assert(offsetof(LPC_FLASHCTRL_Type, FMSW0) == 0x02C, "LPC_FLASHCTRL_Type.FMSW0");
static_assert(offsetof(LPC_FLASHCTRL_Type, FMSW1) == 0x030, "LPC_FLASHCTRL_Type.FMSW1");
static_assert(offsetof(LPC_FLASHCTRL_Type, FMSW2) == 0x034, "LPC_FLASHCTRL_Type.FMSW2");
static_assert(offsetof(LPC_FLASHCTRL_Type, FMSW3) == 0x038, "LPC_FLASHCTRL_Type.FMSW3");
static_assert(offsetof(LPC_FLASHCTRL_Type, FMSTAT) == 0xFE0, "LPC_FLASHCTRL_Type.FMSTAT");
static_assert(offsetof(LPC_FLASHCTRL_Type, FMSTATCLR) == 0xFE8, "LPC_FLASHCTRL_Type.FMSTATCLR");
static_assert(sizeof(LPC_FLASHCTRL_Type) == 0xFEC, "size of LPC_FLASHCTRL_Type");

#endif /* LPC11XX_REGISTERS_H_ */
