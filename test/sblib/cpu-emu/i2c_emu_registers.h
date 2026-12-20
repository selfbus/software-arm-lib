/**
 * Register bits of the LPC111x I2C-bus controller and its pins for the host models and the unit tests of the I2C
 * drivers (NXP user manual UM10398, Rev. 12.4, chapter 15)
 *
 * The driver keeps its own constants (sblib/src/lpc11xx/i2c_master.cpp): the tests do not check the driver against
 * its own values.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef SBLIB_TEST_CPU_EMU_I2C_EMU_REGISTERS_H_
#define SBLIB_TEST_CPU_EMU_I2C_EMU_REGISTERS_H_

#include <cstdint>

namespace i2c_emu_registers
{
    // Control bits, CONSET Table 220 and CONCLR Table 227
    constexpr uint32_t CON_AA = 1u << 2;
    constexpr uint32_t CON_SI = 1u << 3;
    constexpr uint32_t CON_STO = 1u << 4;
    constexpr uint32_t CON_STA = 1u << 5;
    constexpr uint32_t CON_I2EN = 1u << 6;

    // Status codes of the master modes in STAT
    constexpr uint8_t STATUS_BUS_ERROR = 0x00;           //!< Table 242
    constexpr uint8_t STATUS_START_SENT = 0x08;          //!< Table 236/237
    constexpr uint8_t STATUS_REPEATED_START_SENT = 0x10; //!< Table 236/237
    constexpr uint8_t STATUS_ADDRESS_WRITE_ACK = 0x18;   //!< Table 236
    constexpr uint8_t STATUS_ADDRESS_WRITE_NAK = 0x20;   //!< Table 236
    constexpr uint8_t STATUS_DATA_SENT_ACK = 0x28;       //!< Table 236
    constexpr uint8_t STATUS_DATA_SENT_NAK = 0x30;       //!< Table 236
    constexpr uint8_t STATUS_ARBITRATION_LOST = 0x38;    //!< Table 236/237
    constexpr uint8_t STATUS_ADDRESS_READ_ACK = 0x40;    //!< Table 237
    constexpr uint8_t STATUS_ADDRESS_READ_NAK = 0x48;    //!< Table 237
    constexpr uint8_t STATUS_DATA_RECEIVED_ACK = 0x50;   //!< Table 237
    constexpr uint8_t STATUS_DATA_RECEIVED_NAK = 0x58;   //!< Table 237

    // PIO0_4 = SCL and PIO0_5 = SDA in the GPIO port 0 registers (15.6, Table 218; chapter 12, Table 173)
    constexpr uint32_t PIN_SCL_Pos = 4;
    constexpr uint32_t PIN_SCL_Msk = 1u << PIN_SCL_Pos;
    constexpr uint32_t PIN_SDA_Pos = 5;
    constexpr uint32_t PIN_SDA_Msk = 1u << PIN_SDA_Pos;

    // IOCON_PIO0_4 and IOCON_PIO0_5, chapter 8, Table 116 and Table 117
    constexpr uint32_t IOCON_FUNC_Pos = 0;
    constexpr uint32_t IOCON_FUNC_Msk = 0x7u << IOCON_FUNC_Pos;
    constexpr uint32_t IOCON_FUNC_GPIO = 0x0u << IOCON_FUNC_Pos; //!< FUNC 0x0: PIO0_4/PIO0_5 as GPIO
    constexpr uint32_t IOCON_FUNC_I2C = 0x1u << IOCON_FUNC_Pos;  //!< FUNC 0x1: SCL/SDA
    constexpr uint32_t IOCON_I2C_MODE_Pos = 8;
    constexpr uint32_t IOCON_I2C_MODE_Msk = 0x3u << IOCON_I2C_MODE_Pos;
    // I2CMODE 0x0: Standard mode/Fast-mode I2C, 0x2: Fast-mode Plus I2C
    constexpr uint32_t IOCON_I2C_MODE_STANDARD_FAST = 0x0u << IOCON_I2C_MODE_Pos;
    constexpr uint32_t IOCON_I2C_MODE_FAST_PLUS = 0x2u << IOCON_I2C_MODE_Pos;

    // Clock and reset of the block (15.2): SYSAHBCLKCTRL bit 5, Table 21; PRESETCTRL I2C_RST_N bit 1, Table 9
    constexpr uint32_t SYS_AHB_CLK_CTRL_I2C = 1u << 5;
    constexpr uint32_t PRESET_CTRL_I2C_RST_N = 1u << 1;

    // Reset value of SCLH and SCLL (15.7.5)
    constexpr uint32_t SCL_COUNT_RESET = 4;
} // namespace i2c_emu_registers

#endif /* SBLIB_TEST_CPU_EMU_I2C_EMU_REGISTERS_H_ */
