/**
 * Adapter of the I2C line core on the LPC111x, see i2c_line_model.h
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "i2c_line_model.h"
#include "i2c_emu_registers.h"
#include "LPC11xx.h"
#include "sblib/timer.h"

namespace
{
    using namespace i2c_emu_registers;

    // Indices of the MASKED_ACCESS words the model watches: SCL, SDA, both (12.4.1)
    constexpr uint32_t WATCHED_PINS[]{PIN_SCL_Msk, PIN_SDA_Msk, PIN_SCL_Msk | PIN_SDA_Msk};

    bool isGpio(const uint32_t iocon)
    {
        return (iocon & IOCON_FUNC_Msk) == IOCON_FUNC_GPIO;
    }
} // namespace

I2cLineModel::I2cLineModel(const uint32_t sdaReleasedAfter, const bool sclHeld)
    : lines(sdaReleasedAfter, sclHeld),
      hook([this](bool) { return step(); })
{
    for (uint32_t i = 0; i < WATCHED_WORDS; ++i)
    {
        savedWords[i] = _LPC_GPIO0.MASKED_ACCESS[WATCHED_PINS[i]];
        _LPC_GPIO0.MASKED_ACCESS[WATCHED_PINS[i]] = MARKER;
    }
    // The levels of the lines in DATA from the start
    step();
}

I2cLineModel::~I2cLineModel()
{
    for (uint32_t i = 0; i < WATCHED_WORDS; ++i)
    {
        _LPC_GPIO0.MASKED_ACCESS[WATCHED_PINS[i]] = savedWords[i];
    }
}

bool I2cLineModel::step()
{
    const bool sclGpio = isGpio(_LPC_IOCON.PIO0_4);
    const bool sdaGpio = isGpio(_LPC_IOCON.PIO0_5);
    const bool gpio = sclGpio && sdaGpio;
    const uint32_t direction = _LPC_GPIO0.DIR;
    const bool sclOut = sclGpio && ((direction & PIN_SCL_Msk) != 0);
    const bool sdaOut = sdaGpio && ((direction & PIN_SDA_Msk) != 0);

    bool changed = (sclOut != sclOutput) || (sdaOut != sdaOutput) || (gpio != pinsGpio);
    if (gpio && !pinsGpio)
    {
        ++recoveryCount;
    }

    // UM10398 12.3.1: a pin switched to output first drives the level of its line
    if (sclOut && !sclOutput)
    {
        sclLatch = lines.scl();
    }
    if (sdaOut && !sdaOutput)
    {
        sdaLatch = lines.sda();
    }

    // 12.3.1: a write reaches only GPIO outputs. Applied with the direction of this snapshot (gap, see the header).
    for (const uint32_t pins: WATCHED_PINS)
    {
        const uint32_t value = _LPC_GPIO0.MASKED_ACCESS[pins];
        if (value == MARKER)
        {
            continue;
        }
        changed = true;
        if (sclOut && ((pins & PIN_SCL_Msk) != 0))
        {
            sclLatch = (value & PIN_SCL_Msk) != 0;
        }
        if (sdaOut && ((pins & PIN_SDA_Msk) != 0))
        {
            sdaLatch = (value & PIN_SDA_Msk) != 0;
        }
        _LPC_GPIO0.MASKED_ACCESS[pins] = MARKER;
    }
    sclOutput = sclOut;
    sdaOutput = sdaOut;
    pinsGpio = gpio;

    const bool sclDriven = sclOutput && !sclLatch;
    lines.drive(sclDriven, sdaOutput && !sdaLatch);

    // 12.3.1: a GPIO output reads its latch, any other pin the level of the line
    bool scl = lines.scl();
    if (sclOutput)
    {
        scl = sclLatch;
    }
    bool sda = lines.sda();
    if (sdaOutput)
    {
        sda = sdaLatch;
    }
    uint32_t levels = 0;
    if (scl)
    {
        levels |= PIN_SCL_Msk;
    }
    if (sda)
    {
        levels |= PIN_SDA_Msk;
    }
    _LPC_GPIO0.DATA = (_LPC_GPIO0.DATA & ~(PIN_SCL_Msk | PIN_SDA_Msk)) | levels;

    if (sclDriven && !changed)
    {
        // The master keeps SCL low and nothing moves: let the time run, so a time limit of the driver can end it
        setMillis(millis() + 1);
    }
    return false;
}

void I2cLineModel::holdSdaAfterStop()
{
    lines.holdSdaAfterStop();
}

uint32_t I2cLineModel::pulses() const
{
    return lines.pulses();
}

uint32_t I2cLineModel::stops() const
{
    return lines.stops();
}

uint32_t I2cLineModel::starts() const
{
    return lines.starts();
}

uint32_t I2cLineModel::recoveries() const
{
    return recoveryCount;
}
