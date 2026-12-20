/*
  SHT2x - A Humidity Library.

  Supported Sensor modules:
    SHT21-Breakout Module - http://www.moderndevice.com/products/sht21-humidity-sensor
    SHT2x-Breakout Module - http://www.misenso.com/products/001


 * This file is part of SHT2x.
 *
 * SHT2x is free software: you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public License
 * as published by the Free Software Foundation, either version 3 of
 * the License, or(at your option) any later version.
 *
 * SHT2x is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with SHT2x.  If not, see
 * <http://www.gnu.org/licenses/>.
 *
 * Adapted to Selfbus Library by Oliver Stefan (2019)
 * Adapted to I2C functions by Oliver Stefan (2021), now through sblib/i2c_master.h
 */

#include <sblib/i2c/SHT2x.h>
#include "sblib/i2c_master.h"
#include <sblib/timer.h>
#include <cmath>

namespace
{
    // Time limits of the I2C accesses, SHT21 data sheet (version 4, May 2014).
    // Measurement in hold master mode (0xE3, 0xE5): the sensor keeps SCL low until the measurement is done (section
    // 5.4). Table 7 gives at most 85 ms for T with 14 bit and 29 ms for RH with 12 bit, the default resolution of the
    // user register (Table 8). 100 ms cover the longest measurement and the transfer.
    constexpr uint32_t MEASUREMENT_TIMEOUT_MS = 100;
    // Other accesses (user register): no clock stretching
    constexpr uint32_t I2C_TIMEOUT_MS = I2cMaster::DEFAULT_TIMEOUT_MS;
    // Time limit of readSensor() for all attempts of a measurement. It is checked before each attempt, so an attempt
    // that starts just before the limit still runs to its end. One attempt with the retry of the I2C master takes at
    // most 3 * (MEASUREMENT_TIMEOUT_MS + 1) ms (access, bus recovery, access; the recovery pulses take less than 1 ms),
    // so readSensor() returns at the latest about READ_SENSOR_LIMIT_MS + 304 ms = 604 ms after its start.
    constexpr uint32_t READ_SENSOR_LIMIT_MS = 300;
    // Pause after a failed attempt, so a missing sensor is not addressed without a break (as in SHT4x)
    constexpr uint32_t RETRY_PAUSE_MS = 1;
} // namespace

// Specify the constants for water vapor and barometric pressure.
#define WATER_VAPOR 17.62f
#define BAROMETRIC_PRESSURE 243.5f

typedef enum
{
    eSHT2xAddress = 0x40,
} HUM_SENSOR_T;

typedef enum
{
    eTempHoldCmd        = 0xE3,
    eRHumidityHoldCmd   = 0xE5,
    eTempNoHoldCmd      = 0xF3,
    eRHumidityNoHoldCmd = 0xF5,
    eWriteUserReg       = 0xE6,
    eReadUserReg        = 0xE7,
} HUM_MEASUREMENT_CMD_T;

void SHT2xClass::Init()
{
    i2cMaster.initIfNeeded();

    uint8_t result;
    const uint8_t command = eReadUserReg;
    if (i2cMaster.writeReadWithRetry(eSHT2xAddress, &command, 1, &result, 1, I2C_TIMEOUT_MS) == I2cMasterResult::Ok)
    {
        const uint8_t data[] = {(uint8_t)eWriteUserReg, (uint8_t)(result & 0x7E)};
        i2cMaster.writeWithRetry(eSHT2xAddress, data, sizeof(data), I2C_TIMEOUT_MS);
        initialized = true;
    }
}

int SHT2xClass::GetHumidity()
{
    unsigned int value = readSensor(eRHumidityHoldCmd);
    if (value == 0 || !(value & 0x2))
    {
        return 0; // Some unrealistic value
    }

    value = value & 0xFFFC; //remove last two status Bits
    value = 12500 * value;
    value = value / 65536;
    value = value - 600;
    return value; //-600 + 12500 / 65536 * value;  //changed to int and factor 100
}

int SHT2xClass::GetTemperature()
{
    int value = readSensor(eTempHoldCmd);
    if (value == 0 || (value & 0x2))
    {
        return -27300; // Roughly Zero Kelvin indicates an error
    }

    value = value & 0xFFFC; //remove last two status Bits
    value = 17572 * value;
    value = value / 65536;
    value = value - 4685;
    return value; //-4685 + 17572 / 65536 * value;    //changed to int and factor 100
}

float SHT2xClass::GetDewPoint()
{
    const float humidity = GetHumidity();
    const float temperature = GetTemperature();

    // Calculate the intermediate value 'gamma'
    const float gamma = logf(humidity / 100.0f) + WATER_VAPOR * temperature / (BAROMETRIC_PRESSURE + temperature);
    // Calculate dew point in Celsius
    const float dewPoint = BAROMETRIC_PRESSURE * gamma / (WATER_VAPOR - gamma);

    return dewPoint;
}

uint16_t SHT2xClass::readSensor(const uint8_t command)
{
    const uint32_t start = millis(); // start of the time limit READ_SENSOR_LIMIT_MS

    if (!initialized)
    {
        Init();
    }

    if (initialized)
    {
        uint8_t result[3];
        // loop to receive measurement result within the timeout period, no new attempt once the limit is reached
        while (true)
        {
            if (elapsed(start) >= READ_SENSOR_LIMIT_MS)
            {
                return 0;
            }
            if (i2cMaster.writeReadWithRetry(eSHT2xAddress, &command, 1, result, 3, MEASUREMENT_TIMEOUT_MS) ==
                I2cMasterResult::Ok)
            {
                break;
            }
            delay(RETRY_PAUSE_MS);
        }

        // CRC check
        if (crc8(result, 2) != result[2])
        {
            return 0;
        }

        // Concatenate result Bytes
        return ((result[0] << 8) | (result[1] << 0));
    }
    else
    {
        return 0;
    }
}

uint8_t SHT2xClass::crc8(const uint8_t* data, const uint8_t len)
{
    // CRC-8 formula from page 14 of SHT spec pdf
    // Sensirion_Humidity_Sensors_SHT2x_CRC_Calculation.pdf
    uint8_t crc = 0x00;

    for (uint8_t j = len; j; --j)
    {
        crc ^= *data++;

        for (uint8_t i = 8; i; --i)
        {
            constexpr uint8_t POLY = 0x31;
            crc = (crc & 0x80) ? (crc << 1) ^ POLY : (crc << 1);
        }
    }
    return crc;
}
