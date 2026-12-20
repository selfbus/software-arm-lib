# CMSIS_CORE_LPC11xx for Cmake

## Overview

This project provides a CMake-based build system for the
ARM Cortex-M0 CMSIS core files targeting the NXP LPC1115 microcontroller.
It uses ARM CMSIS 3.20 core files together with NXP's LPC11xx device-specific headers.

## Contents and origin

UM10398 is the NXP user manual "LPC111x/LPC11Cxx User manual" (Rev. 12.4, 22 December 2016).

| File | Origin | License | Source |
|---|---|---|---|
| `inc/core_cm0.h` | ARM CMSIS | BSD-3-Clause style | ARM CMSIS 3.20 |
| `inc/core_cmFunc.h` | ARM CMSIS | BSD-3-Clause style | ARM CMSIS 3.20 |
| `inc/core_cmInstr.h` | ARM CMSIS | BSD-3-Clause style | ARM CMSIS 3.20 |
| `inc/LPC11xx.h` | NXP, without the interrupt numbers | NXP (see the file header) | NXP |
| `inc/lpc11xx_irqn.h` | own text | GPL-3 | UM10398, chapter 6 (Table 55) and chapter 28 (Table 428) |
| `inc/system_LPC11xx.h` | own text | GPL-3 | UM10398, chapter 3 (SYSCON) |
| `src/system_LPC11xx.c` | own text | GPL-3 | UM10398, ch. 3; register sequence of `SystemInit()` from CMSIS V1.00 |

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

See [CMSIS END USER LICENSE AGREEMENT](docs/CMSIS%20END%20USER%20LICENCE%20AGREEMENT.pdf) for the ARM CMSIS license terms.

The interrupt numbers and the system initialization are own text under the GNU General Public License version 3,
written from UM10398:

- [inc/lpc11xx_irqn.h](inc/lpc11xx_irqn.h)
- [inc/system_LPC11xx.h](inc/system_LPC11xx.h)
- [src/system_LPC11xx.c](src/system_LPC11xx.c)

## Inspired and adapted from
mariosk8s´s https://github.com/mariosk8s/CMSIS_CORE_LPC11xx
