/**
 * I2C-bus master, see i2c_master.h
 *
 * The parameter checks do not depend on the controller: buffers and lengths of write(), read(), writeRead() and of
 * the ...WithRetry() functions here, initialized, address and time limit in I2cMaster::parametersValid()
 * (i2c_master.h), the constants in i2c_master.h. The error handling of the ...WithRetry() functions is here as well.
 * init(), transfer() and recoverBus() for the LPC111x I2C-bus controller are in lpc11xx/i2c_master.cpp.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "sblib/i2c_master.h"

I2cMaster i2cMaster;

bool I2cMaster::isInitialized() const
{
    return initialized;
}

void I2cMaster::initIfNeeded()
{
    if (!initialized)
    {
        init();
    }
}

I2cMasterResult I2cMaster::write(const uint8_t address, const uint8_t* data, const uint32_t length,
                                 const uint32_t timeoutMs)
{
    if ((data == nullptr) || (length == 0))
    {
        return I2cMasterResult::InvalidParameter;
    }
    return transfer(address, data, length, nullptr, 0, timeoutMs);
}

I2cMasterResult I2cMaster::read(const uint8_t address, uint8_t* data, const uint32_t length, const uint32_t timeoutMs)
{
    if ((data == nullptr) || (length == 0))
    {
        return I2cMasterResult::InvalidParameter;
    }
    return transfer(address, nullptr, 0, data, length, timeoutMs);
}

I2cMasterResult I2cMaster::writeRead(const uint8_t address, const uint8_t* txData, const uint32_t txLength,
                                     uint8_t* rxData, const uint32_t rxLength, const uint32_t timeoutMs)
{
    if ((txData == nullptr) || (txLength == 0) || (rxData == nullptr) || (rxLength == 0))
    {
        return I2cMasterResult::InvalidParameter;
    }
    return transfer(address, txData, txLength, rxData, rxLength, timeoutMs);
}

I2cMasterResult I2cMaster::writeWithRetry(const uint8_t address, const uint8_t* data, const uint32_t length,
                                          const uint32_t timeoutMs)
{
    if ((data == nullptr) || (length == 0))
    {
        return I2cMasterResult::InvalidParameter;
    }
    return transferWithRetry(address, data, length, nullptr, 0, timeoutMs);
}

I2cMasterResult I2cMaster::readWithRetry(const uint8_t address, uint8_t* data, const uint32_t length,
                                         const uint32_t timeoutMs)
{
    if ((data == nullptr) || (length == 0))
    {
        return I2cMasterResult::InvalidParameter;
    }
    return transferWithRetry(address, nullptr, 0, data, length, timeoutMs);
}

I2cMasterResult I2cMaster::writeReadWithRetry(const uint8_t address, const uint8_t* txData, const uint32_t txLength,
                                              uint8_t* rxData, const uint32_t rxLength, const uint32_t timeoutMs)
{
    if ((txData == nullptr) || (txLength == 0) || (rxData == nullptr) || (rxLength == 0))
    {
        return I2cMasterResult::InvalidParameter;
    }
    return transferWithRetry(address, txData, txLength, rxData, rxLength, timeoutMs);
}

I2cMasterResult I2cMaster::transferWithRetry(const uint8_t address, const uint8_t* txData, const uint32_t txLength,
                                             uint8_t* rxData, const uint32_t rxLength, const uint32_t timeoutMs)
{
    I2cMasterResult result = transfer(address, txData, txLength, rxData, rxLength, timeoutMs);
    if ((result == I2cMasterResult::Timeout) || (result == I2cMasterResult::BusError))
    {
        // After a time limit in the middle of a read the slave can still hold SDA low; the controller reset sends
        // no STOP. The second attempt follows whatever the recovery returns.
        recoverBus(timeoutMs);
        result = transfer(address, txData, txLength, rxData, rxLength, timeoutMs);
    }
    else if (result == I2cMasterResult::ArbitrationLost)
    {
        result = transfer(address, txData, txLength, rxData, rxLength, timeoutMs);
    }
    return result;
}
