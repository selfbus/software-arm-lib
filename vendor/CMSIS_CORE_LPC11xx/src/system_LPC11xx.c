/**
 * System and clock initialization of the LPC111x (Cortex-M0)
 *
 * Written from the NXP user manual UM10398 (Rev. 12.4, 22 December 2016), chapter 3
 * "LPC111x/LPC11Cxx System configuration (SYSCON)". Section numbers below refer to this manual.
 *
 * SystemInit() uses the same register sequence and values as the CMSIS system_LPC11xx.c V1.00 (ARM, 2009)
 * it replaces, including the 200-loop oscillator wait and the 1-0-1 writes to the clock update registers;
 * each value was checked against UM10398.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "system_LPC11xx.h"
#include "LPC11xx.h"

enum
{
    // Clock sources (3.4)
    IRC_FREQUENCY = 12000000,     //!< Internal RC oscillator, Hz
    SYS_OSC_FREQUENCY = 12000000, //!< Crystal at the system oscillator, Hz

    // PDRUNCFG power-down bits, 0 = powered (3.5.36, Table 44)
    PDRUN_SYS_OSC_PD = 1 << 5, //!< SYSOSC_PD system oscillator
    PDRUN_SYS_PLL_PD = 1 << 7, //!< SYSPLL_PD system PLL

    // SYSOSCCTRL (3.5.5, Table 12): oscillator not bypassed, FREQRANGE 1 - 20 MHz
    SYS_OSC_CTRL_VALUE = 0x00,

    // Busy loop after powering up the system oscillator, before it is selected as PLL input
    SYS_OSC_STARTUP_LOOPS = 200,

    // SYSPLLCLKSEL (3.5.9, Table 16)
    PLL_CLK_SEL_IRC = 0x0,     //!< IRC oscillator
    PLL_CLK_SEL_SYS_OSC = 0x1, //!< System oscillator
    PLL_CLK_SEL_Msk = 0x3,

    // SYSPLLCLKUEN, MAINCLKUEN (3.5.10, 3.5.12): ENA
    CLOCK_UPDATE_ENABLE = 0x1,

    // SYSPLLCTRL (3.5.3, Table 10): M = MSEL + 1, P = 2^PSEL. 12 MHz * 4 = 48 MHz, FCCO = 2 * P * 48 MHz
    // = 192 MHz (3.11.4.1, Table 47)
    PLL_MSEL_Msk = 0x1f,
    PLL_PSEL_Pos = 5,
    PLL_MSEL = 3, //!< M = 4
    PLL_PSEL = 1, //!< P = 2
    PLL_CTRL_VALUE = (PLL_PSEL << PLL_PSEL_Pos) | PLL_MSEL,

    // SYSPLLSTAT (3.5.4, Table 11)
    PLL_STAT_LOCK = 0x1,

    // MAINCLKSEL (3.5.11, Table 18)
    MAIN_CLK_SEL_IRC = 0x0,       //!< IRC oscillator
    MAIN_CLK_SEL_PLL_INPUT = 0x1, //!< Input clock to the system PLL
    MAIN_CLK_SEL_WDT_OSC = 0x2,   //!< Watchdog oscillator
    MAIN_CLK_SEL_PLL_OUT = 0x3,   //!< System PLL clock out
    MAIN_CLK_SEL_Msk = 0x3,

    // SYSAHBCLKDIV (3.5.13, Table 20): divide by 1, 0 = system clock disabled
    AHB_CLK_DIV_VALUE = 1,
    AHB_CLK_DIV_Msk = 0xff,

    // SYSAHBCLKCTRL (3.5.14, Table 21): clock enable bits
    AHB_CLK_SYS = 1 << 0,         //!< SYS
    AHB_CLK_ROM = 1 << 1,         //!< ROM
    AHB_CLK_RAM = 1 << 2,         //!< RAM
    AHB_CLK_FLASH_REG = 1 << 3,   //!< FLASHREG
    AHB_CLK_FLASH_ARRAY = 1 << 4, //!< FLASHARRAY
    AHB_CLK_GPIO = 1 << 6,        //!< GPIO
    AHB_CLK_IOCON = 1 << 16,      //!< IOCON
    AHB_CLK_CTRL_VALUE = AHB_CLK_SYS | AHB_CLK_ROM | AHB_CLK_RAM | AHB_CLK_FLASH_REG | AHB_CLK_FLASH_ARRAY |
                         AHB_CLK_GPIO | AHB_CLK_IOCON,

    // SSP0CLKDIV, UARTCLKDIV, SSP1CLKDIV (3.5.15 - 3.5.17): divide by 1
    PERIPHERAL_CLK_DIV_VALUE = 1,

    // WDTOSCCTRL (3.5.6, Table 13): wdt_osc_clk = Fclkana / (2 * (1 + DIVSEL))
    WDT_OSC_DIV_SEL_Msk = 0x1f,
    WDT_OSC_FREQ_SEL_Pos = 5,
    WDT_OSC_FREQ_SEL_Msk = 0xf,
};

uint32_t SystemCoreClock = SYS_OSC_FREQUENCY * (PLL_MSEL + 1) / AHB_CLK_DIV_VALUE;

/**
 * @brief Analog output frequency Fclkana of the watchdog oscillator per FREQSEL value (3.5.6, Table 13).
 * @details FREQSEL 0 is not listed in the manual, 0 Hz is used for it.
 */
static const uint32_t WDT_OSC_ANALOG_FREQUENCY[16] = {
        0,       600000,  1050000, 1400000, 1750000, 2100000, 2400000, 2700000,
        3000000, 3250000, 3500000, 3750000, 4000000, 4200000, 4400000, 4600000,
};

/**
 * @brief Frequency of the watchdog oscillator output wdt_osc_clk from WDTOSCCTRL (3.5.6).
 */
static uint32_t wdtOscFrequency(void)
{
    const uint32_t control = LPC_SYSCON->WDTOSCCTRL;
    const uint32_t analogFrequency = WDT_OSC_ANALOG_FREQUENCY[(control >> WDT_OSC_FREQ_SEL_Pos) & WDT_OSC_FREQ_SEL_Msk];
    return analogFrequency / (2 * (1 + (control & WDT_OSC_DIV_SEL_Msk)));
}

/**
 * @brief Frequency of the system PLL input sys_pllclkin from SYSPLLCLKSEL (3.5.9), 0 for a reserved value.
 */
static uint32_t pllInputFrequency(void)
{
    switch (LPC_SYSCON->SYSPLLCLKSEL & PLL_CLK_SEL_Msk)
    {
        case PLL_CLK_SEL_IRC:
            return IRC_FREQUENCY;
        case PLL_CLK_SEL_SYS_OSC:
            return SYS_OSC_FREQUENCY;
        default:
            return 0;
    }
}

void SystemCoreClockUpdate(void)
{
    uint32_t mainClock = 0;
    switch (LPC_SYSCON->MAINCLKSEL & MAIN_CLK_SEL_Msk)
    {
        case MAIN_CLK_SEL_IRC:
            mainClock = IRC_FREQUENCY;
            break;
        case MAIN_CLK_SEL_PLL_INPUT:
            mainClock = pllInputFrequency();
            break;
        case MAIN_CLK_SEL_WDT_OSC:
            mainClock = wdtOscFrequency();
            break;
        default: // MAIN_CLK_SEL_PLL_OUT: FCLKOUT = M * FCLKIN (3.11.4.1)
            mainClock = pllInputFrequency() * ((LPC_SYSCON->SYSPLLCTRL & PLL_MSEL_Msk) + 1);
            break;
    }

    const uint32_t divider = LPC_SYSCON->SYSAHBCLKDIV & AHB_CLK_DIV_Msk;
    if (divider == 0)
    {
        SystemCoreClock = 0; // System clock disabled (3.5.13)
    }
    else
    {
        SystemCoreClock = mainClock / divider;
    }
}

void SystemInit(void)
{
    // System oscillator on (3.5.36), frequency range 1 - 20 MHz (3.5.5), short wait for it to start
    LPC_SYSCON->PDRUNCFG &= ~PDRUN_SYS_OSC_PD;
    LPC_SYSCON->SYSOSCCTRL = SYS_OSC_CTRL_VALUE;
    for (uint32_t i = 0; i < SYS_OSC_STARTUP_LOOPS; ++i)
    {
        __NOP();
    }

    // System oscillator as PLL input (3.5.9). The update takes effect when ENA goes from 0 to 1 (3.5.10).
    LPC_SYSCON->SYSPLLCLKSEL = PLL_CLK_SEL_SYS_OSC;
    LPC_SYSCON->SYSPLLCLKUEN = CLOCK_UPDATE_ENABLE;
    LPC_SYSCON->SYSPLLCLKUEN = 0;
    LPC_SYSCON->SYSPLLCLKUEN = CLOCK_UPDATE_ENABLE;
    while ((LPC_SYSCON->SYSPLLCLKUEN & CLOCK_UPDATE_ENABLE) == 0)
    {
    }

    // PLL dividers, then power up the PLL and wait for lock (3.11.1, 3.11.2). After reset the PLL is still
    // powered down when the dividers are written (3.11.3); after the bootloader it already runs with these values.
    LPC_SYSCON->SYSPLLCTRL = PLL_CTRL_VALUE;
    LPC_SYSCON->PDRUNCFG &= ~PDRUN_SYS_PLL_PD;
    while ((LPC_SYSCON->SYSPLLSTAT & PLL_STAT_LOCK) == 0)
    {
    }

    // Main clock = PLL output (3.5.11), update with ENA from 0 to 1 (3.5.12)
    LPC_SYSCON->MAINCLKSEL = MAIN_CLK_SEL_PLL_OUT;
    LPC_SYSCON->MAINCLKUEN = CLOCK_UPDATE_ENABLE;
    LPC_SYSCON->MAINCLKUEN = 0;
    LPC_SYSCON->MAINCLKUEN = CLOCK_UPDATE_ENABLE;
    while ((LPC_SYSCON->MAINCLKUEN & CLOCK_UPDATE_ENABLE) == 0)
    {
    }

    // System clock divider (3.5.13), clock gates (3.5.14), peripheral clock dividers (3.5.15 - 3.5.17)
    LPC_SYSCON->SYSAHBCLKDIV = AHB_CLK_DIV_VALUE;
    LPC_SYSCON->SYSAHBCLKCTRL = AHB_CLK_CTRL_VALUE;
    LPC_SYSCON->SSP0CLKDIV = PERIPHERAL_CLK_DIV_VALUE;
    LPC_SYSCON->UARTCLKDIV = PERIPHERAL_CLK_DIV_VALUE;
    LPC_SYSCON->SSP1CLKDIV = PERIPHERAL_CLK_DIV_VALUE;
}
