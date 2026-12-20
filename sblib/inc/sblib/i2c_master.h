/**
 * I2C-bus master (polling, no interrupt, no slave mode) for the I2C-bus controller of the LPC111x
 * (transport in src/lpc11xx/i2c_master.cpp).
 *
 * Written from the NXP user manual UM10398 (Rev. 12.4, 22 December 2016), chapter 15 "I2C-bus controller":
 * basic configuration 15.2, pins 15.6 (Table 218), registers 15.7 (Table 219 to Table 227), bit rate 15.7.5 with
 * Table 226, master transmitter and receiver mode 15.8.1/15.8.2, status codes Table 236 (master transmitter),
 * Table 237 (master receiver) and Table 242 (miscellaneous states), special cases 15.10.6.3 to 15.10.6.5
 * (Fig 59, Fig 60). The states are listed with their table in lpc11xx/i2c_master.cpp.
 *
 * A call returns Timeout at the first check after more than timeoutMs have passed since the call began. millis()
 * counts in steps of 1 ms, so a call can end up to about 1 ms after its time limit. The time base is millis(), so the
 * functions must not be called with the SysTick interrupt disabled or from an interrupt with a higher priority than
 * SysTick.
 *
 * The driver assumes a single master on the bus. If no START is possible within half the time limit, it forces the
 * access (15.10.6.3, Fig 59). On a bus with a second master this would disturb that master's transfer.
 *
 * Error handling for sensor drivers: writeWithRetry(), readWithRetry() and writeReadWithRetry() apply one rule for all
 * callers. Timeout or BusError: recoverBus() once, then one more attempt. ArbitrationLost: one more attempt without
 * recovery. AddressNak and DataNak: no further attempt, the caller gets the result (for example a sensor that does
 * not acknowledge its address while it measures).
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef SBLIB_I2C_MASTER_H_
#define SBLIB_I2C_MASTER_H_

#include <stdint.h>

/**
 * @brief Result of an I2C master call.
 */
enum class I2cMasterResult : uint8_t
{
    Ok = 0,               //!< Transfer complete, STOP sent
    AddressNak = 1,       //!< Slave address not acknowledged (Table 236 0x20, Table 237 0x48), STOP sent
    DataNak = 2,          //!< Data byte not acknowledged (Table 236 0x30), STOP sent
    ArbitrationLost = 3,  //!< Another master won the bus (Table 236/237 0x38), bus released, no retry
    BusError = 4,         //!< Illegal START or STOP (Table 242 0x00) or unexpected state; SDA still low after recovery
    Timeout = 5,          //!< Time limit of the call passed; the controller is reset to idle
    InvalidParameter = 6, //!< Not initialized, address above 0x7F, no buffer, length 0 or time limit below 2 ms
};

/**
 * @brief SCL bit rate.
 */
enum class I2cMasterSpeed : uint32_t
{
    Standard100kHz = 100000, //!< Standard-mode
    Fast400kHz = 400000,     //!< Fast-mode
};

/**
 * @brief I2C-bus master on the pins PIO0_4 (SCL) and PIO0_5 (SDA) of the LPC111x.
 *        The bus needs external pull-ups.
 */
class I2cMaster
{
public:
    /// Default time limit of a call in milliseconds
    static constexpr uint32_t DEFAULT_TIMEOUT_MS = 10;

    /// Smallest time limit in milliseconds. millis() counts in steps of 1 ms, so a limit of 1 ms can end after
    /// almost 0 ms, and the forced access after half the limit would start at once.
    static constexpr uint32_t MIN_TIMEOUT_MS = 2;

    /// Highest 7-bit slave address
    static constexpr uint8_t ADDRESS_MAX = 0x7F;

    /// Most clock pulses of recoverBus() (UM10398 15.10.6.4, UM10204 3.1.16)
    static constexpr uint32_t RECOVERY_PULSES_MAX = 9;

    /// Half a clock period of recoverBus() in microseconds, for 100 kHz
    static constexpr uint32_t RECOVERY_HALF_PERIOD_US = 5;

    /**
     * @brief Configure the pins, the clock and the bit rate and enable the controller as master.
     *
     * @param speed SCL bit rate, derived from SystemCoreClock.
     */
    void init(I2cMasterSpeed speed = I2cMasterSpeed::Standard100kHz);

    /**
     * @brief Tell whether init() was called. Drivers call initIfNeeded(), so that the bit rate chosen by the
     *        application stays.
     *
     * @return true if init() was called.
     */
    bool isInitialized() const;

    /**
     * @brief Call init() with the default bit rate unless init() was called before. For the drivers of the I2C
     *        devices: a bit rate the application has chosen stays.
     */
    void initIfNeeded();

    /**
     * @brief Send bytes to a slave: START, SLA+W, data, STOP.
     *
     * @param address   7-bit slave address.
     * @param data      Bytes to send.
     * @param length    Length of data, at least 1.
     * @param timeoutMs Time limit for the whole transfer in milliseconds, at least MIN_TIMEOUT_MS.
     * @return Result of the transfer.
     */
    I2cMasterResult write(uint8_t address, const uint8_t* data, uint32_t length,
                          uint32_t timeoutMs = DEFAULT_TIMEOUT_MS);

    /**
     * @brief Receive bytes from a slave: START, SLA+R, data (the last byte without acknowledge), STOP.
     *
     * @param address   7-bit slave address.
     * @param data      Buffer for the received bytes.
     * @param length    Length of data, at least 1.
     * @param timeoutMs Time limit for the whole transfer in milliseconds, at least MIN_TIMEOUT_MS.
     * @return Result of the transfer.
     */
    I2cMasterResult read(uint8_t address, uint8_t* data, uint32_t length, uint32_t timeoutMs = DEFAULT_TIMEOUT_MS);

    /**
     * @brief Send bytes and receive bytes after a repeated START: START, SLA+W, txData, Sr, SLA+R, rxData, STOP.
     *
     * @param address   7-bit slave address.
     * @param txData    Bytes to send.
     * @param txLength  Length of txData, at least 1.
     * @param rxData    Buffer for the received bytes.
     * @param rxLength  Length of rxData, at least 1.
     * @param timeoutMs Time limit for the whole transfer in milliseconds, at least MIN_TIMEOUT_MS.
     * @return Result of the transfer.
     */
    I2cMasterResult writeRead(uint8_t address, const uint8_t* txData, uint32_t txLength, uint8_t* rxData,
                              uint32_t rxLength, uint32_t timeoutMs = DEFAULT_TIMEOUT_MS);

    /**
     * @brief Free a bus that a slave blocks with SDA held low (UM10398 15.10.6.4, Fig 60; UM10204 3.1.16
     *        "Bus clear").
     *
     * @details The pins are switched to GPIO and up to 9 clock pulses are sent on SCL until the slave releases
     *          SDA, then a STOP (SDA rises while SCL is high). Then the pins return to I2C and the controller is
     *          enabled again; the START of the next transfer synchronizes the slaves.
     *
     * @param timeoutMs Time limit in milliseconds for SCL to go high (a slave can hold SCL), at least MIN_TIMEOUT_MS.
     * @return Ok if SDA is high, BusError if SDA is still low after 9 pulses or if SDA is still low after the STOP,
     *         Timeout if SCL stays low, InvalidParameter if not initialized or the time limit is below MIN_TIMEOUT_MS.
     */
    I2cMasterResult recoverBus(uint32_t timeoutMs = DEFAULT_TIMEOUT_MS);

    /**
     * @brief write() with the error handling for sensor drivers (see the file comment).
     *
     * @details Each attempt and the recovery use timeoutMs, so the call takes at most about three times timeoutMs.
     * @return Result of the last attempt.
     */
    I2cMasterResult writeWithRetry(uint8_t address, const uint8_t* data, uint32_t length,
                                   uint32_t timeoutMs = DEFAULT_TIMEOUT_MS);

    /**
     * @brief read() with the error handling for sensor drivers (see the file comment).
     *
     * @details Each attempt and the recovery use timeoutMs, so the call takes at most about three times timeoutMs.
     * @return Result of the last attempt.
     */
    I2cMasterResult readWithRetry(uint8_t address, uint8_t* data, uint32_t length,
                                  uint32_t timeoutMs = DEFAULT_TIMEOUT_MS);

    /**
     * @brief writeRead() with the error handling for sensor drivers (see the file comment).
     *
     * @details Each attempt and the recovery use timeoutMs, so the call takes at most about three times timeoutMs.
     * @return Result of the last attempt.
     */
    I2cMasterResult writeReadWithRetry(uint8_t address, const uint8_t* txData, uint32_t txLength, uint8_t* rxData,
                                       uint32_t rxLength, uint32_t timeoutMs = DEFAULT_TIMEOUT_MS);

private:
    I2cMasterResult transferWithRetry(uint8_t address, const uint8_t* txData, uint32_t txLength, uint8_t* rxData,
                                      uint32_t rxLength, uint32_t timeoutMs);

    /**
     * @brief Transfer of the MCU: txLength bytes to send, then rxLength bytes to receive after a repeated START.
     */
    I2cMasterResult transfer(uint8_t address, const uint8_t* txData, uint32_t txLength, uint8_t* rxData,
                             uint32_t rxLength, uint32_t timeoutMs);

    /**
     * @brief Parameter check of transfer() and recoverBus(): init() called, time limit at
     *        least MIN_TIMEOUT_MS, address at most ADDRESS_MAX.
     *
     * @return true if the call may access the bus.
     */
    bool parametersValid(const uint32_t timeoutMs, const uint8_t address = 0) const
    {
        return initialized && (timeoutMs >= MIN_TIMEOUT_MS) && (address <= ADDRESS_MAX);
    }

    bool initialized = false; //!< init() was called
};

/**
 * @brief The I2C master of the LPC111x (the chip has one I2C-bus controller).
 */
extern I2cMaster i2cMaster;

#endif /* SBLIB_I2C_MASTER_H_ */
