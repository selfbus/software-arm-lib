/**
 * Core of the host models of the I2C lines SCL and SDA while an I2C master drives them as GPIOs, for the tests of the
 * bus recovery
 *
 * The core knows no register. An adapter per MCU reports what the master does (LPC111x:
 * test/sblib/cpu-emu/i2c_line_model.h). Both lines are open-drain with pull-ups. The slave
 *  - holds SDA low until the master has sent sdaReleasedAfter clock pulses and releases it while SCL is low in the
 *    last of them (0: SDA free, NEVER: held),
 *  - holds SCL low if sclHeld is set,
 *  - pulls SDA low again right after the first STOP if holdSdaAfterStop() was called.
 * The core counts clock pulses (SCL released while the master does not pull SDA low), STOP (SDA rises while SCL is
 * high) and START (SDA falls while SCL is high, UM10204 3.1.4) over its lifetime.
 *
 * Several changes in one report are applied in the order SCL falls, SDA changes, SCL rises; START and STOP therefore
 * need a report of their own.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef SBLIB_TEST_COMMON_I2C_LINE_CORE_H_
#define SBLIB_TEST_COMMON_I2C_LINE_CORE_H_

#include <cstdint>

/// Lines SCL and SDA with a slave that holds them, see the file comment
class I2cLineCore
{
public:
    /// The slave never releases SDA
    static constexpr uint32_t NEVER = UINT32_MAX;

    /// Both lines free
    I2cLineCore() = default;

    /// The slave holds SDA low until sdaReleasedAfter clock pulses (0: free, NEVER: held), SCL if sclHeld.
    explicit I2cLineCore(const uint32_t sdaReleasedAfter, const bool sclHeld = false)
    {
        holdSda(sdaReleasedAfter);
        holdScl(sclHeld);
    }

    /// The slave holds SDA low until the master has sent releasedAfter pulses in total (0: free, NEVER: held).
    void holdSda(const uint32_t releasedAfter)
    {
        releaseAfter = releasedAfter;
        slaveSda = (releasedAfter != 0);
    }

    /// The slave holds SCL low (true) or releases it.
    void holdScl(const bool held)
    {
        slaveScl = held;
    }

    /// The slave pulls SDA low again right after the first STOP and holds it.
    void holdSdaAfterStop()
    {
        holdAfterStop = true;
    }

    /// Report whether the master pulls SCL and SDA low now; several changes as in the file comment.
    void drive(const bool sclLow, const bool sdaLow)
    {
        if (sclLow && !masterScl)
        {
            pullSclLow();
        }
        if (sdaLow != masterSda)
        {
            changeSda(sdaLow);
        }
        if (!sclLow && masterScl)
        {
            releaseScl();
        }
    }

    /// @return Level of SCL (true: high).
    [[nodiscard]] bool scl() const
    {
        return !masterScl && !slaveScl;
    }

    /// @return Level of SDA (true: high).
    [[nodiscard]] bool sda() const
    {
        return !masterSda && !slaveSda;
    }

    /// @return true while the slave holds SDA low.
    [[nodiscard]] bool slaveHoldsSda() const
    {
        return slaveSda;
    }

    /// @return Clock pulses of the master.
    [[nodiscard]] uint32_t pulses() const
    {
        return pulseCount;
    }

    /// @return STOP conditions on the lines.
    [[nodiscard]] uint32_t stops() const
    {
        return stopCount;
    }

    /// @return START conditions on the lines.
    [[nodiscard]] uint32_t starts() const
    {
        return startCount;
    }

private:
    void pullSclLow()
    {
        // SCL falls in the last pulse the slave needs: it releases SDA while SCL is low
        if (slaveSda && ((pulseCount + 1) >= releaseAfter))
        {
            slaveSda = false;
        }
        masterScl = true;
    }

    void changeSda(const bool sdaLow)
    {
        const bool sclWasHigh = scl();
        const bool sdaWasHigh = sda();
        masterSda = sdaLow;
        // A change of SDA while SCL stays high is a START or a STOP (UM10204 3.1.4)
        if (sclWasHigh && !sdaWasHigh && sda())
        {
            countStop();
        }
        if (sclWasHigh && sdaWasHigh && !sda())
        {
            ++startCount;
        }
    }

    void countStop()
    {
        ++stopCount;
        if (!holdAfterStop)
        {
            return;
        }
        // The slave takes the clock of the STOP as one more bit and pulls SDA low again
        holdAfterStop = false;
        holdSda(NEVER);
    }

    void releaseScl()
    {
        masterScl = false;
        if (!masterSda)
        {
            ++pulseCount;
        }
    }

    uint32_t releaseAfter = 0;
    bool slaveSda = false;       //!< the slave holds SDA low
    bool slaveScl = false;       //!< the slave holds SCL low
    bool holdAfterStop = false;  //!< the slave pulls SDA low again after the first STOP
    bool masterScl = false;      //!< the master pulls SCL low
    bool masterSda = false;      //!< the master pulls SDA low
    uint32_t pulseCount = 0;
    uint32_t stopCount = 0;
    uint32_t startCount = 0;
};

#endif /* SBLIB_TEST_COMMON_I2C_LINE_CORE_H_ */
