/*
  SHT4x - a Temperature and Humidity Library.
*/
/*
 * Copyright (c) 2021, Sensirion AG
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * * Redistributions of source code must retain the above copyright notice, this
 *   list of conditions and the following disclaimer.
 *
 * * Redistributions in binary form must reproduce the above copyright notice,
 *   this list of conditions and the following disclaimer in the documentation
 *   and/or other materials provided with the distribution.
 *
 * * Neither the name of Sensirion AG nor the names of its
 *   contributors may be used to endorse or promote products derived from
 *   this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * This file is part of SHT4x.
 *
 * Sensirion code adapted to Selfbus Library by Doumanix (2023)
 */

#include <sblib/i2c/SHT4x.h>
#include "sblib/i2c_master.h"
#include <sblib/timer.h>


#define WATER_VAPOR         (17.62f) //!< constant for water vapor
#define BAROMETRIC_PRESSURE (243.5f) //!< constant for barometric pressure

namespace
{
    // Time limit of each I2C access. SHT4x data sheet (version 6, February 2023), section 4.1: no clock stretching;
    // a read header during the measurement is not acknowledged. Table 5: a measurement takes at most 6.9 ms (high
    // repeatability); readSensor() polls for it with AddressNak.
    constexpr uint32_t I2C_TIMEOUT_MS = 10;

    // Response of a measurement: temperature and humidity, each two bytes followed by their CRC-8
    constexpr uint8_t RESPONSE_LENGTH = 6;
    constexpr uint8_t TEMPERATURE_OFFSET = 0;
    constexpr uint8_t HUMIDITY_OFFSET = 3;
    constexpr uint8_t WORD_LENGTH = 2; //!< bytes of a value; its CRC-8 follows

    // Humidity, SHT4x data sheet, section 4.6: RH = -6 + 125 * ticks / (2^16 - 1) %RH; values below 0 %RH and above
    // 100 %RH are not physical
    constexpr float HUMIDITY_AT_ZERO_TICKS_RH = -6.0f;
    constexpr float HUMIDITY_RANGE_RH = 125.0f;
    constexpr float TICKS_MAX = 65535.0f;
    constexpr float HUMIDITY_MIN_RH = 0.0f;
    constexpr float HUMIDITY_MAX_RH = 100.0f;
} // namespace

bool SHT4xClass::init()
{
    i2cMaster.initIfNeeded();

    const bool initialized = writeCommand(Sht4xCommand::softReset);
    delay(1);
    return initialized;
}

bool SHT4xClass::measureHighPrecision()
{
    this->temperature = 0;
    this->humidity = 0;

    uint16_t tTicks = 0;
    uint16_t hTicks = 0;

    if (!measureHighPrecisionTicks(tTicks, hTicks))
    {
        return false;
    }

    this->temperature = convertTicksToCelsius(tTicks);
    this->humidity = convertTicksToPercentRH(hTicks);
    return true;
}

bool SHT4xClass::measureHighPrecisionTicks(uint16_t& temperatureTicks, uint16_t& humidityTicks)
{
    uint8_t buffer[6] = {};

    if (!readSensor(Sht4xCommand::measHi, buffer, sizeof(buffer) / sizeof(*buffer)))
    {
        return false;
    }

    temperatureTicks = buffer[0];
    temperatureTicks <<= 8;
    temperatureTicks |= buffer[1];
    humidityTicks = buffer[3];
    humidityTicks <<= 8;
    humidityTicks |= buffer[4];
    return true;
}


float SHT4xClass::convertTicksToCelsius(const uint16_t ticks)
{
    return static_cast<float>(ticks * 175.0f / 65535.0f - 45.0f);
}

float SHT4xClass::convertTicksToPercentRH(const uint16_t ticks)
{
    const float humidity = ticks * HUMIDITY_RANGE_RH / TICKS_MAX + HUMIDITY_AT_ZERO_TICKS_RH;

    // Limit the values that are not physical
    if (humidity < HUMIDITY_MIN_RH)
    {
        return HUMIDITY_MIN_RH;
    }
    if (humidity > HUMIDITY_MAX_RH)
    {
        return HUMIDITY_MAX_RH;
    }
    return humidity;
}

float SHT4xClass::getHumidity() const
{
    return this->humidity;
}

float SHT4xClass::getTemperature() const
{
    return this->temperature;
}

float SHT4xClass::getDewPoint()
{
  /*
    float humidity = getHumidity();
    float temperature = getTemperature();

    // Calculate the intermediate value 'gamma'
    float gamma = logf(humidity / 100.0f) + WATER_VAPOR * temperature / (BAROMETRIC_PRESSURE + temperature);
    // Calculate dew point in Celsius
    float dewPoint = BAROMETRIC_PRESSURE * gamma / (WATER_VAPOR - gamma);

    return (dewPoint);
  */
    return (-1.0f); // function not implemented
}

uint32_t SHT4xClass::getSerialnumber()
{
    uint8_t result[6] = {};
    if (!readSensor(Sht4xCommand::getSerial, result, sizeof(result) / sizeof(*result)))
    {
        return 0;
    }

    uint32_t serialnumber = static_cast<uint32_t>(result[0]) << 24;
    serialnumber |= static_cast<uint32_t>(result[1]) << 16;
    serialnumber |= static_cast<uint32_t>(result[3]) << 8;
    serialnumber |= static_cast<uint32_t>(result[4]);
    return serialnumber;
}

/******************************************************************************
 * Private Functions
 ******************************************************************************/
bool SHT4xClass::writeCommand(Sht4xCommand command)
{
    const auto cmd = (uint8_t)command;
    return i2cMaster.writeWithRetry(eSHT4xAddress, &cmd, sizeof(cmd), I2C_TIMEOUT_MS) == I2cMasterResult::Ok;
}

bool SHT4xClass::readSensor(const Sht4xCommand command, uint8_t* buffer, uint8_t bufferLength)
{
    I2cMasterResult result;

    // each response is 6 bytes in size, so if buffer is smaller we can't process the response
    // as the crc would be incomplete
    if (bufferLength < 6)
    {
        return false;
    }

    if (!writeCommand(command))
    {
        return false;
    }

    const uint32_t timeout = millis() + 300; // 300ms timeout for I2C communication
    // loop to receive measurement result within the timeout period
    do
    {
        if (millis() > timeout)
        {
            return false;
        }
        delay(1);
        // AddressNak while the sensor measures
        result = i2cMaster.readWithRetry(eSHT4xAddress, buffer, RESPONSE_LENGTH, I2C_TIMEOUT_MS);
    }
    while (result != I2cMasterResult::Ok);

    // check if CRC of measure result is valid
    const uint8_t* temperature = buffer + TEMPERATURE_OFFSET;
    const uint8_t* humidity = buffer + HUMIDITY_OFFSET;
    return (temperature[WORD_LENGTH] == crc8(temperature, WORD_LENGTH)) &&
           (humidity[WORD_LENGTH] == crc8(humidity, WORD_LENGTH));
}

uint8_t SHT4xClass::crc8(const uint8_t* data, int len)
{
    /*
     *
     * CRC-8 formula from page 14 of SHT spec pdf
     *
     * Test data 0xBE, 0xEF should yield 0x92
     *
     * Initialization data 0xFF
     * Polynomial 0x31 (x8 + x5 +x4 +1)
     * Final XOR 0x00
     */

    uint8_t crc(0xFF);

    for (int j = len; j; --j)
    {
        crc ^= *data++;

        for (int i = 8; i; --i)
        {
            constexpr uint8_t POLYNOMIAL(0x31);
            crc = (crc & 0x80) ? (crc << 1) ^ POLYNOMIAL : (crc << 1);
        }
    }
    return crc;
}
