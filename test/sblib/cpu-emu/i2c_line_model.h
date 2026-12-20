/**
 * Adapter of the I2C line core (test/common/i2c_line_core.h) on the LPC111x: the lines SCL (PIO0_4) and SDA (PIO0_5)
 * while the I2C master drives them as GPIOs for the bus recovery (UM10398 15.10.6.4, Fig 60)
 *
 * The model is a wait hook (wait_hook.h) for its lifetime. In each wait of the driver it takes a snapshot of the pins
 * and tells the core whether the master pulls SCL or SDA low:
 *  - a pin is a GPIO output if its DIR bit is set and it has the GPIO function in IOCON (Table 116/117),
 *  - a pin that becomes an output takes the level of its line into its latch; a write reaches the latch only while
 *    the pin is an output (12.3.1),
 *  - the driver writes the output value through MASKED_ACCESS[0x10], [0x20] or [0x30] (12.4.1). The model keeps the
 *    value MARKER in these words; another value at the next snapshot is a write of the driver.
 * DATA bits 4 and 5 read the latch of an output, else the level of the line.
 *
 * Gap: a snapshot does not show the order of the accesses between two waits; the model applies a write as if it came
 * after the DIR value of the snapshot. That pullLow() sets DIR before the value is checked on the device.
 *
 * The model counts the recovery runs (the pins change from I2C to GPIO). If the master holds SCL low and nothing
 * changes in a wait, the model advances millis() by 1 ms, so a time limit of the driver ends the call.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef SBLIB_TEST_CPU_EMU_I2C_LINE_MODEL_H_
#define SBLIB_TEST_CPU_EMU_I2C_LINE_MODEL_H_

#include <cstdint>
#include "wait_hook.h"
#include "../../common/i2c_line_core.h"

/// Lines of the I2C master as GPIOs with a slave that holds SDA, see the file comment
class I2cLineModel
{
public:
    /// The slave never releases SDA
    static constexpr uint32_t NEVER = I2cLineCore::NEVER;

    /// Value of the watched MASKED_ACCESS words between two waits (reserved bits 31:12, UM10398 Table 173)
    static constexpr uint32_t MARKER = 0xA5A50000u;

    /// Install the model in the waits for its lifetime; the slave holds the lines as in I2cLineCore.
    explicit I2cLineModel(uint32_t sdaReleasedAfter, bool sclHeld = false);
    ~I2cLineModel();

    I2cLineModel(const I2cLineModel&) = delete;
    I2cLineModel& operator=(const I2cLineModel&) = delete;

    /// The slave pulls SDA low again right after the first STOP and holds it.
    void holdSdaAfterStop();

    /// @return Clock pulses of the master.
    [[nodiscard]] uint32_t pulses() const;

    /// @return STOP conditions on the lines.
    [[nodiscard]] uint32_t stops() const;

    /// @return START conditions on the lines.
    [[nodiscard]] uint32_t starts() const;

    /// @return Recovery runs: changes of the pins from the I2C function to GPIO.
    [[nodiscard]] uint32_t recoveries() const;

private:
    /// Number of watched MASKED_ACCESS words
    static constexpr uint32_t WATCHED_WORDS = 3;

    /// Snapshot of the pins in a wait, see the file comment. @return false (no register a driver waits for).
    bool step();

    I2cLineCore lines;
    bool sclOutput = false; //!< the SCL pin is a GPIO output
    bool sdaOutput = false; //!< the SDA pin is a GPIO output
    bool sclLatch = true;   //!< output latch of the SCL pin (true: high)
    bool sdaLatch = true;   //!< output latch of the SDA pin (true: high)
    bool pinsGpio = true;   //!< the pins had the GPIO function at the last snapshot (no recovery run before)
    uint32_t recoveryCount = 0;
    uint32_t savedWords[WATCHED_WORDS]{}; //!< the watched words before the model, restored at the end
    WaitHook hook; //!< last member: installed when the state above is ready
};

#endif /* SBLIB_TEST_CPU_EMU_I2C_LINE_MODEL_H_ */
