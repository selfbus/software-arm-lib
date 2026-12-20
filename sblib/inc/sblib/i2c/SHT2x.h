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


#ifndef SBLIB_I2C_SHT2X_H_
#define SBLIB_I2C_SHT2X_H_

#include <cstdint>


class SHT2xClass
{
public:
    /**
     * Create the SHT2xClass
     */
    SHT2xClass() = default;
    ~SHT2xClass() = default;

    /**
     * Initialize the SHTxx sensor
     */
    void Init();

    /**
     * Get humidity from SHT2x sensor
     * @return The humidity with factor 100 (2045 = 20,45%rH)
     */
    int GetHumidity();

    /**
    * Get temperature from SHT2x sensor
    * @return Temperature with factor 100 (2045 = 20,45°C)
    */
    int GetTemperature();

    /**
     * Get the current dew point based on the current humidity and temperature
     * @return The dew point in °C 
     */
    float GetDewPoint();

private:
    /**
     * Start humidity or temperature measurement (hold master) and performs validation of measured data
     *
     * @param command  Measurement command for Temperature (0xE3) or rHumidity (0xE5)
     *
     * @return the measurement data including two status bits
     */
    uint16_t readSensor(uint8_t command);
    bool initialized = false;

protected:
    /**
     * Performs a CRC8 calculation on the supplied values.
     *
     * @param data  Pointer to the data to use when calculating the CRC8.
     * @param len   The number of bytes in 'data'.
     *
     * @return The computed CRC8 value.
     */
    static uint8_t crc8(const uint8_t* data, uint8_t len);
};

#endif /* SBLIB_I2C_SHT2X_H_ */
