# CMSIS core and device headers for the LPC1115 (CMSIS_CORE_LPC11xx)

## Overview

This project provides the CMSIS core and device headers for the NXP LPC1115 (Arm Cortex-M0) together with a
CMake-based build system. The Cortex-M0 core headers are the ARM CMSIS 3.20 headers (BSD-3-Clause style license).
The device headers and the system initialization are own text, written from the NXP user manual UM10398 (GPL-3, see
License).

## Contents and origin

UM10398 is the NXP user manual "LPC111x/LPC11Cxx User manual" (Rev. 12.4, 22 December 2016).

| File | Origin | License | Source |
|---|---|---|---|
| `inc/core_cm0.h` | ARM CMSIS | BSD-3-Clause style | ARM CMSIS 3.20 |
| `inc/core_cmFunc.h` | ARM CMSIS | BSD-3-Clause style | ARM CMSIS 3.20 |
| `inc/core_cmInstr.h` | ARM CMSIS | BSD-3-Clause style | ARM CMSIS 3.20 |
| `inc/LPC11xx.h` | own text | GPL-3 | UM10398, chapter 2 (Fig 7) and the headings of the register overview tables |
| `inc/lpc11xx_irqn.h` | own text | GPL-3 | UM10398, chapter 6 (Table 55) and chapter 28 (Table 428) |
| `inc/lpc11xx_registers.h` | own text | GPL-3 | UM10398, chapters 3, 4, 8, 12-15, 19, 21, 22, 25, 26 |
| `inc/system_LPC11xx.h` | own text | GPL-3 | UM10398, chapter 3 (SYSCON) |
| `src/system_LPC11xx.c` | own text | GPL-3 | UM10398, ch. 3; register sequence of `SystemInit()` from CMSIS V1.00 |
| `inc/NXP/crp.h` | NXP, included by `out-cs-bim112/src/crp.cpp` (software-arm-incubation) | NXP (see the file header) | NXP |

`CMakeLists.txt`, `CMakePresets.json` and `LPC11xx_src.cmake` are the build files of this project. `liblinks.xml` is an
NXP LPCXpresso IDE file.

`LPC11xx.h` reads `lpc11xx_irqn.h`, `core_cm0.h`, `system_LPC11xx.h` and `lpc11xx_registers.h` in this order.
`lpc11xx_registers.h` needs the access qualifiers of `core_cm0.h` and stops with an error when it is included on its
own: include `LPC11xx.h`.

## Differences to the NXP header

The NXP `LPC11xx.h` was replaced by own text. The names the callers use are kept, offsets and sizes of the common
fields are the same. These names no longer exist:

- The C_CAN block (LPC11Cxx only): `LPC_CAN_TypeDef`, `LPC_CAN`, `LPC_CAN_BASE`. `CAN_IRQn` is kept (Table 55).
- Four SYSCON registers: `STARTAPRP1`, `STARTERP1`, `STARTRSRP1CLR`, `STARTSRP1` (0x210 to 0x22C is reserved in
  Table 7). `IRQLATENCY` (0x170) is new.
- The UART register `FIFOLVL` (0x058) is a gap now, the size of the block is unchanged.

Gaps in the register blocks are named `gap_<offset>` (the offset in hex). The only exception is `RESERVED0[1]` of the
IOCON block (offset 0x004), which the library uses. There are no compatibility names for the removed ones; code that
uses them does not compile.

`SystemCoreClockUpdate()` computes some cases differently from the NXP version:

- Watchdog oscillator as clock source: frequencies from UM10398 Table 13 (0.6 to 4.6 MHz, FREQSEL 0 gives 0); the
  NXP table went from 0.4 to 3.4 MHz.
- `SYSPLLCLKSEL` = 2 is reserved (Table 16) and gives 0; the NXP version read it as the watchdog oscillator.
- The bypass bits in `SYSPLLCTRL` (0x180) are not evaluated; Table 10 lists bits 31:7 as reserved.
- `SYSAHBCLKDIV` = 0 gives `SystemCoreClock` = 0 (system clock disabled, Table 20) instead of a division by zero.

With the setting of `SystemInit()` both versions give 48 MHz.

## Supported Architectures

The build supports multiple target architectures via the `CMSIS_ARCHITECTURE` cache variable:

| Architecture | Target Library           | Description                                                   |
|--------------|--------------------------|---------------------------------------------------------------|
| `arm`        | `CMSIS_CORE_LPC11xx_arm` | Cross-compilation for ARM Cortex-M0 (requires toolchain file) |
| `x86`        | `CMSIS_CORE_LPC11xx_x86` | Native 32-bit build for testing/emulation                     |
| `x64`        | `CMSIS_CORE_LPC11xx_x64` | Native 64-bit build for testing/emulation                     |

The x86/x64 builds define `IAP_EMULATION` for use in host-based unit testing.

## Requirements

- [CMake](https://cmake.org/download/) >= 3.28
- [Ninja](https://ninja-build.org/) (Multi-Config generator)
- For ARM builds: `arm-none-eabi` toolchain of [MCUXpresso](https://www.nxp.com/design/design-center/software/development-software/mcuxpresso-software-and-tools-/mcuxpresso-integrated-development-environment-ide:MCUXpresso-IDE)

## Building with Presets

```bash
# ARM target (Debug + Release)
cmake --workflow --preset build-arm-all

# x64 target (Debug + Release)
cmake --workflow --preset build-x64-all

# x86 target (Debug + Release)
cmake --workflow --preset build-x86-all
```

Or configure and build individually:

```bash
cmake --preset arm
cmake --build --preset debug-arm
```

## License

The ARM CMSIS core headers carry a BSD-3-Clause style license in their file headers
("Copyright (c) 2009 - 2013 ARM LIMITED. All rights reserved. Redistribution and use in source and binary forms,
with or without modification, are permitted provided that the following conditions are met: ..."):

- [inc/core_cm0.h](inc/core_cm0.h)
- [inc/core_cmFunc.h](inc/core_cmFunc.h)
- [inc/core_cmInstr.h](inc/core_cmInstr.h)

See these headers for the full license terms.

The device headers and the system initialization are own text under the GNU General Public License version 3, written
from UM10398:

- [inc/LPC11xx.h](inc/LPC11xx.h)
- [inc/lpc11xx_irqn.h](inc/lpc11xx_irqn.h)
- [inc/lpc11xx_registers.h](inc/lpc11xx_registers.h)
- [inc/system_LPC11xx.h](inc/system_LPC11xx.h)
- [src/system_LPC11xx.c](src/system_LPC11xx.c)

The NXP file `inc/NXP/crp.h` keeps the license in its file header.
The ARM CMSIS core headers above keep their BSD-3-Clause style license.

## Inspired and adapted from
mariosk8s´s https://github.com/mariosk8s/CMSIS_CORE_LPC11xx
