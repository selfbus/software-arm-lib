/**
 * System and clock initialization of the LPC111x (Cortex-M0): SystemInit(), SystemCoreClockUpdate(), SystemCoreClock
 *
 * Host test copy of vendor/CMSIS_CORE_LPC11xx/inc/system_LPC11xx.h, SystemCoreClock is defined in system_lpc11xx.cpp.
 * Same interface as the CMSIS system file, written from the NXP user manual UM10398 (Rev. 12.4),
 * chapter 3 "LPC111x/LPC11Cxx System configuration (SYSCON)".
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef SYSTEM_LPC11XX_H_
#define SYSTEM_LPC11XX_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Frequency of the system clock (core clock) in Hz.
 * @details 48 MHz after SystemInit(). Call SystemCoreClockUpdate() after changing the clock registers.
 */
extern uint32_t SystemCoreClock;

/**
 * @brief Sets up the clocks after reset, called by the start-up code before the C++ constructors and main().
 * @details System oscillator 12 MHz, system PLL M = 4, P = 2 (48 MHz), main clock = PLL output,
 *          AHB clock divider 1, clocks of the used blocks enabled, SPI0, UART and SPI1 clock dividers 1.
 */
void SystemInit(void);

/**
 * @brief Calculates SystemCoreClock from the current clock registers.
 */
void SystemCoreClockUpdate(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_LPC11XX_H_ */
