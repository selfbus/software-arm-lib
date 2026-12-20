/**
 * Interrupt numbers of the LPC111x (LPC1100XL series, e.g. LPC1115/303)
 *
 * Written from the NXP user manual UM10398 (Rev. 12.4, 22 December 2016): peripheral interrupts from chapter 6,
 * Table 55, Cortex-M0 exceptions from chapter 28, Table 428. Names are the CMSIS names the callers use.
 *
 * Shared by the target header LPC11xx.h (vendor/CMSIS_CORE_LPC11xx/inc) and the host emulation
 * (test/sblib/cpu-emu/LPC11xx.h). core_cm0.h needs IRQn_Type, so both device headers read this file before it.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef LPC11XX_IRQN_H_
#define LPC11XX_IRQN_H_

/**
 * Interrupt numbers as used by the CMSIS NVIC functions.
 * Peripheral interrupts 0..31: chapter 6, Table 55. Cortex-M0 exceptions: chapter 28, Table 428; their CMSIS
 * number is the exception number minus 16, so it is negative.
 */
typedef enum IRQn
{
    NonMaskableInt_IRQn = 2 - 16,
    HardFault_IRQn = 3 - 16,
    SVCall_IRQn = 11 - 16,
    PendSV_IRQn = 14 - 16,
    SysTick_IRQn = 15 - 16,

    // Start logic wake-up, PIO0_0..PIO0_11 and PIO1_0
    WAKEUP0_IRQn = 0,
    WAKEUP1_IRQn = 1,
    WAKEUP2_IRQn = 2,
    WAKEUP3_IRQn = 3,
    WAKEUP4_IRQn = 4,
    WAKEUP5_IRQn = 5,
    WAKEUP6_IRQn = 6,
    WAKEUP7_IRQn = 7,
    WAKEUP8_IRQn = 8,
    WAKEUP9_IRQn = 9,
    WAKEUP10_IRQn = 10,
    WAKEUP11_IRQn = 11,
    WAKEUP12_IRQn = 12,
    CAN_IRQn = 13,         //!< C_CAN, LPC11Cxx only
    SSP1_IRQn = 14,
    I2C_IRQn = 15,
    TIMER_16_0_IRQn = 16,
    TIMER_16_1_IRQn = 17,
    TIMER_32_0_IRQn = 18,
    TIMER_32_1_IRQn = 19,
    SSP0_IRQn = 20,
    UART_IRQn = 21,
    Reserved0_IRQn = 22,
    Reserved1_IRQn = 23,
    ADC_IRQn = 24,
    WDT_IRQn = 25,
    BOD_IRQn = 26,
    FMC_IRQn = 27,         //!< reserved in Table 55, name kept for existing code
    EINT3_IRQn = 28,       //!< GPIO port 3
    EINT2_IRQn = 29,       //!< GPIO port 2
    EINT1_IRQn = 30,       //!< GPIO port 1
    EINT0_IRQn = 31        //!< GPIO port 0
} IRQn_Type;

#endif /* LPC11XX_IRQN_H_ */
