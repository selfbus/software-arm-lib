/*
  SHT4x - A Humidity Library.

  Supported Sensor modules:
    SHT41-Breakout Module - http://www.moderndevice.com/products/SHT41-humidity-sensor
    SHT4x-Breakout Module - http://www.misenso.com/products/001


 * This file is part of SHT4x.
 *
 * SHT4x is free software: you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public License
 * as published by the Free Software Foundation, either version 3 of
 * the License, or(at your option) any later version.
 *
 * SHT4x is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with SHT4x.  If not, see
 * <http://www.gnu.org/licenses/>.
 *
 * Adapted to Selfbus Library by Oliver Stefan (2019)
 * Adapted to I2C functions by Oliver Stefan (2021), now through sblib/i2c_master.h
 */

/*
 * This file is part of SHT4x.
 *
 *  Sensirion code adapted to Selfbus Library by Doumanix (2023)
 */


#ifndef SBLIB_I2C_SHT4X_H_
#define SBLIB_I2C_SHT4X_H_

#include <cstdint>


enum class Sht4xCommand : uint8_t
{
    measHi = 0xFD,
    measMed = 0xF6,
    measLo = 0xE0,
    getSerial = 0x89,
    softReset = 0x94,
    measHiHeatHiLong = 0x39,
    measHiHeatHiShort = 0x32,
    measHiHeatMidLong = 0x2F,
    measHiHeatMidShort = 0x24,
    measHiHeatLoLong = 0x1E,
    measHiHeatLoShort = 0x15,
    testTrash = 0x0D
};

class SHT4xClass
{
private:
    float temperature = 0;
    float humidity = 0;

    bool readSensor(Sht4xCommand command, uint8_t* buffer, uint8_t bufferLength);
    bool writeCommand(Sht4xCommand command);

    /**
     * SHT4x command for a single shot measurement with high repeatability.
     *
     * @param temperatureTicks Temperature ticks. Convert to degrees celsius by
     * (175 * value / 65535) - 45
     *
     * @param humidityTicks Humidity ticks. Convert to %RH by (125 *
     * value / 65535) - 6
     *
     * @return true on success, false if the measurement failed or the CRC is wrong
     */
    bool measureHighPrecisionTicks(uint16_t &temperatureTicks, uint16_t &humidityTicks);

    static float convertTicksToCelsius(uint16_t);
    static float convertTicksToPercentRH(uint16_t);

    /**
     * Do a CRC validation of result
     *
     * @param data  Pointer to the data to use when calculating the CRC8.
     * @param len   The number of bytes in 'data'.
     *
     * @return CRC result value
     */
    static uint8_t crc8(const uint8_t* data, int len);

    static constexpr uint8_t eSHT4xAddress = 0x44;

public:
    /**
     * Initialize the SHT4x sensor
     * @return True if successfully initialized, otherwise false
     */
    bool init();

    /**
     * Get relative humidity from SHT4x sensor
     * @return the relative humidity in %RH as float, from 0 to 100. The sensor formula gives -6 ... 119 %RH; as
     *         recommended by the data sheet (section 4.6) the driver limits lower values to 0 and higher values to
     *         100. 0 also after a failed measurement.
     */
    float getHumidity() const;

    /**
     * Get Temperature from SHT4x sensor
     * @return the current temperature in degree C as float
     */
    float getTemperature() const;

    /**
     * SHT4x command for a single shot measurement with high repeatability.
     * @return true on success, and false otherwise
     */
    bool measureHighPrecision();

    /**
     * Not implemented: does not calculate the dew point and always returns -1.0.
     * @return always -1.0
     */
    float getDewPoint();

    uint32_t getSerialnumber();
};

#endif /* SBLIB_I2C_SHT4X_H_ */
