/**
 * Host emulation of the LPC111x device header for the unit tests: interrupt numbers, Cortex-M0 configuration and
 * the peripheral register blocks as variables _LPC_* (defined in system_lpc11xx.cpp) instead of fixed addresses
 *
 * The interrupt numbers and the register layout are the ones of the target, from
 * vendor/CMSIS_CORE_LPC11xx/inc/lpc11xx_irqn.h and lpc11xx_registers.h. They are included by a relative path,
 * so the vendor directory with the target LPC11xx.h stays out of the host include path. __I, __O and __IO come
 * from the host core_cm0.h in this directory. C_CAN is not included.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef CPU_EMU_LPC11XX_H_
#define CPU_EMU_LPC11XX_H_

#ifdef __cplusplus
extern "C" {
#endif

// IRQn_Type, needed by core_cm0.h
#include "../../../vendor/CMSIS_CORE_LPC11xx/inc/lpc11xx_irqn.h"

// Cortex-M0 configuration for core_cm0.h, as on the target
#define __MPU_PRESENT 0
#define __NVIC_PRIO_BITS 2
#define __Vendor_SysTickConfig 0

#include "core_cm0.h"
#include "system_LPC11xx.h"

// Register structures, with __I, __O and __IO of the host core_cm0.h
#include "../../../vendor/CMSIS_CORE_LPC11xx/inc/lpc11xx_registers.h"

// Emulated register blocks
extern LPC_I2C_TypeDef _LPC_I2C;
extern LPC_WDT_TypeDef _LPC_WDT;
extern LPC_UART_TypeDef _LPC_UART;
extern LPC_TMR_TypeDef _LPC_TMR16B0;
extern LPC_TMR_TypeDef _LPC_TMR16B1;
extern LPC_TMR_TypeDef _LPC_TMR32B0;
extern LPC_TMR_TypeDef _LPC_TMR32B1;
extern LPC_ADC_TypeDef _LPC_ADC;
extern LPC_PMU_TypeDef _LPC_PMU;
extern LPC_FLASHCTRL_Type _LPC_FLASHCTRL;
extern LPC_SSP_TypeDef _LPC_SSP0;
extern LPC_SSP_TypeDef _LPC_SSP1;
extern LPC_IOCON_TypeDef _LPC_IOCON;
extern LPC_SYSCON_TypeDef _LPC_SYSCON;
extern LPC_GPIO_TypeDef _LPC_GPIO0;
extern LPC_GPIO_TypeDef _LPC_GPIO1;
extern LPC_GPIO_TypeDef _LPC_GPIO2;
extern LPC_GPIO_TypeDef _LPC_GPIO3;

#define LPC_I2C (&_LPC_I2C)
#define LPC_WDT (&_LPC_WDT)
#define LPC_UART (&_LPC_UART)
#define LPC_TMR16B0 (&_LPC_TMR16B0)
#define LPC_TMR16B1 (&_LPC_TMR16B1)
#define LPC_TMR32B0 (&_LPC_TMR32B0)
#define LPC_TMR32B1 (&_LPC_TMR32B1)
#define LPC_ADC (&_LPC_ADC)
#define LPC_PMU (&_LPC_PMU)
#define LPC_FLASHCTRL (&_LPC_FLASHCTRL)
#define LPC_SSP0 (&_LPC_SSP0)
#define LPC_SSP1 (&_LPC_SSP1)
#define LPC_IOCON (&_LPC_IOCON)
#define LPC_SYSCON (&_LPC_SYSCON)
#define LPC_GPIO0 (&_LPC_GPIO0)
#define LPC_GPIO1 (&_LPC_GPIO1)
#define LPC_GPIO2 (&_LPC_GPIO2)
#define LPC_GPIO3 (&_LPC_GPIO3)

// platform.cpp computes IOCON register addresses from the block base; on the host that is the instance
#define LPC_IOCON_BASE (LPC_IOCON)

#ifdef __cplusplus
}
#endif

#endif /* CPU_EMU_LPC11XX_H_ */
