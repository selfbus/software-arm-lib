/**
 * Device header of the LPC111x (LPC1100XL series, e.g. LPC1115/303) for CMSIS: Cortex-M0 configuration, base
 * addresses and pointers to the peripheral register blocks
 *
 * Written from the NXP user manual UM10398 (Rev. 12.4, 22 December 2016). Base addresses: memory map of the
 * LPC1100XL series (chapter 2, Fig 7) and the headings of the register overview tables named in
 * lpc11xx_registers.h, which holds the register layout; lpc11xx_irqn.h holds the interrupt numbers.
 * Names are the CMSIS names the callers use.
 * C_CAN (LPC11Cxx only) is not included.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef LPC11XX_H_
#define LPC11XX_H_

#pragma GCC system_header // device header: no warnings from these macros in the callers (e.g. old-style casts)

#ifdef __cplusplus
extern "C" {
#endif

// IRQn_Type, needed by core_cm0.h
#include "lpc11xx_irqn.h"

// Cortex-M0 configuration for core_cm0.h
#define __MPU_PRESENT 0          //!< no memory protection unit
#define __NVIC_PRIO_BITS 2       //!< 4 interrupt priority levels (6.3)
#define __Vendor_SysTickConfig 0 //!< SysTick_Config() of core_cm0.h is used

#include "core_cm0.h"
#include "system_LPC11xx.h"

// Register structures, with __I, __O and __IO of core_cm0.h
#include "lpc11xx_registers.h"

// Memory regions (Fig 7)
#define LPC_FLASH_BASE 0x00000000UL
#define LPC_RAM_BASE 0x10000000UL
#define LPC_APB0_BASE 0x40000000UL //!< APB peripherals
#define LPC_AHB_BASE 0x50000000UL  //!< AHB peripherals (GPIO)

// APB peripherals, base address from the heading of each register overview table
#define LPC_I2C_BASE 0x40000000UL       //!< Table 219
#define LPC_WDT_BASE 0x40004000UL       //!< Table 343
#define LPC_UART_BASE 0x40008000UL      //!< Table 184
#define LPC_CT16B0_BASE 0x4000C000UL    //!< Table 296
#define LPC_CT16B1_BASE 0x40010000UL    //!< Table 297
#define LPC_CT32B0_BASE 0x40014000UL    //!< Table 328
#define LPC_CT32B1_BASE 0x40018000UL    //!< Table 329
#define LPC_ADC_BASE 0x4001C000UL       //!< Table 363
#define LPC_PMU_BASE 0x40038000UL       //!< Table 49
#define LPC_FLASHCTRL_BASE 0x4003C000UL //!< Table 409
#define LPC_SSP0_BASE 0x40040000UL      //!< Table 207
#define LPC_IOCON_BASE 0x40044000UL     //!< Table 104
#define LPC_SYSCON_BASE 0x40048000UL    //!< Table 7
#define LPC_SSP1_BASE 0x40058000UL      //!< Table 208

// GPIO ports, Table 173: port n at 0x5000 0000 + n * 0x1 0000
#define LPC_GPIO_BASE 0x50000000UL
#define LPC_GPIO0_BASE 0x50000000UL
#define LPC_GPIO1_BASE 0x50010000UL
#define LPC_GPIO2_BASE 0x50020000UL
#define LPC_GPIO3_BASE 0x50030000UL

// Register blocks
#define LPC_I2C ((LPC_I2C_TypeDef *)LPC_I2C_BASE)
#define LPC_WDT ((LPC_WDT_TypeDef *)LPC_WDT_BASE)
#define LPC_UART ((LPC_UART_TypeDef *)LPC_UART_BASE)
#define LPC_TMR16B0 ((LPC_TMR_TypeDef *)LPC_CT16B0_BASE)
#define LPC_TMR16B1 ((LPC_TMR_TypeDef *)LPC_CT16B1_BASE)
#define LPC_TMR32B0 ((LPC_TMR_TypeDef *)LPC_CT32B0_BASE)
#define LPC_TMR32B1 ((LPC_TMR_TypeDef *)LPC_CT32B1_BASE)
#define LPC_ADC ((LPC_ADC_TypeDef *)LPC_ADC_BASE)
#define LPC_PMU ((LPC_PMU_TypeDef *)LPC_PMU_BASE)
#define LPC_FLASHCTRL ((LPC_FLASHCTRL_Type *)LPC_FLASHCTRL_BASE)
#define LPC_SSP0 ((LPC_SSP_TypeDef *)LPC_SSP0_BASE)
#define LPC_SSP1 ((LPC_SSP_TypeDef *)LPC_SSP1_BASE)
#define LPC_IOCON ((LPC_IOCON_TypeDef *)LPC_IOCON_BASE)
#define LPC_SYSCON ((LPC_SYSCON_TypeDef *)LPC_SYSCON_BASE)
#define LPC_GPIO0 ((LPC_GPIO_TypeDef *)LPC_GPIO0_BASE)
#define LPC_GPIO1 ((LPC_GPIO_TypeDef *)LPC_GPIO1_BASE)
#define LPC_GPIO2 ((LPC_GPIO_TypeDef *)LPC_GPIO2_BASE)
#define LPC_GPIO3 ((LPC_GPIO_TypeDef *)LPC_GPIO3_BASE)

#ifdef __cplusplus
}
#endif

#endif /* LPC11XX_H_ */
