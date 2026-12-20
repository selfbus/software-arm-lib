/**
 * Unit tests of the measurement conversion of SHT4xClass::measureHighPrecision() (sblib/src/i2c/SHT4x.cpp) with the
 * host model of the I2C controller
 *
 * measureHighPrecision() writes the command 0xFD and reads 6 bytes: temperature ticks, CRC, humidity ticks, CRC
 * (SHT4x data sheet, section 4.5). The test plays the answer and checks getTemperature() and getHumidity().
 *
 * Simulated time: delay() advances millis() through __WFI() (wfiSystemTimeInc = 1).
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "sblib/i2c/SHT4x.h"
#include "sblib/i2c_master.h"
#include "sblib/platform.h"
#include "sblib/timer.h"
#include "i2c_bus_model.h"
#include <catch.hpp>
#include <vector>

extern unsigned int wfiSystemTimeInc;

namespace
{
    using namespace i2c_emu_registers;

    // Temperature ticks of all cases: 0x6666 = 25 degree celsius (175 * 26214 / 65535 - 45 = 25.0)
    constexpr uint16_t TEMPERATURE_TICKS = 0x6666;

    // CRC-8 of the data sheet, independent of the driver; 0xBE 0xEF gives 0x92
    constexpr uint8_t CRC_POLYNOMIAL = 0x31;
    constexpr uint8_t CRC_INITIAL_VALUE = 0xFF;
    constexpr uint8_t CRC_TOP_BIT_Msk = 0x80;
    constexpr int BITS_IN_BYTE = 8;
    constexpr uint8_t LOW_BYTE_Msk = 0xFF;
    constexpr uint8_t CRC_INVALID_FLIP = 0x01; //!< flipped in a CRC to make it invalid

    uint8_t crc(const uint8_t high, const uint8_t low)
    {
        uint8_t value = CRC_INITIAL_VALUE;
        const uint8_t data[2] = {high, low};
        for (const uint8_t byte: data)
        {
            value ^= byte;
            for (int bit = 0; bit < BITS_IN_BYTE; ++bit)
            {
                if ((value & CRC_TOP_BIT_Msk) != 0)
                {
                    value = static_cast<uint8_t>((value << 1) ^ CRC_POLYNOMIAL);
                }
                else
                {
                    value = static_cast<uint8_t>(value << 1);
                }
            }
        }
        return value;
    }

    // measureHighPrecision: write the command byte (address 0x44: 0x88), then read 6 bytes (address 0x44: 0x89)
    std::vector<I2cModelStep> measureSteps(const uint16_t humidityTicks, const bool validCrc)
    {
        const uint8_t th = TEMPERATURE_TICKS >> BITS_IN_BYTE;
        const uint8_t tl = TEMPERATURE_TICKS & LOW_BYTE_Msk;
        const uint8_t hh = humidityTicks >> BITS_IN_BYTE;
        const uint8_t hl = humidityTicks & LOW_BYTE_Msk;
        uint8_t humidityCrc = crc(hh, hl);
        if (!validCrc)
        {
            humidityCrc ^= CRC_INVALID_FLIP;
        }
        return {{STATUS_START_SENT, 0},
                {STATUS_ADDRESS_WRITE_ACK, 0},
                {STATUS_DATA_SENT_ACK, 0},
                {STATUS_ADDRESS_READ_ACK, 0},
                {STATUS_DATA_RECEIVED_ACK, th},
                {STATUS_DATA_RECEIVED_ACK, tl},
                {STATUS_DATA_RECEIVED_ACK, crc(th, tl)},
                {STATUS_DATA_RECEIVED_ACK, hh},
                {STATUS_DATA_RECEIVED_ACK, hl},
                {STATUS_DATA_RECEIVED_NAK, humidityCrc}};
    }

    bool measure(SHT4xClass& sensor, const uint16_t humidityTicks, const bool validCrc = true)
    {
        I2cBusModel::initMaster();

        const std::vector<I2cModelStep> steps = measureSteps(humidityTicks, validCrc);
        I2cBusModel model(steps);
        setMillis(1000);
        wfiSystemTimeInc = 1;
        model.start();
        const bool result = sensor.measureHighPrecision();
        const bool idle = model.waitIdle();
        model.stop();
        wfiSystemTimeInc = 0;
        REQUIRE(idle);
        REQUIRE(model.stepsUsed() == steps.size());
        return result;
    }
} // namespace

TEST_CASE("I2C SHT4x CRC of the test model", "[i2c][sht4x]")
{
    REQUIRE(crc(0xBE, 0xEF) == 0x92);
}

TEST_CASE("I2C SHT4x measureHighPrecision converts the ticks within the limits", "[i2c][sht4x]")
{
    struct Case
    {
        uint16_t humidityTicks;
        float humidity;
    };

    // Humidity = 125 * ticks / 65535 - 6 (SHT4x data sheet, section 4.6)
    const Case testCase = GENERATE(
        // The middle: 0x8000 = 32768 -> 56.5010 %RH
        Case{0x8000, 56.5010f},
        // 0x4000 = 16384 -> 25.2505 %RH
        Case{0x4000, 25.2505f},
        // Just below 100 %RH: 0xD900 = 55552 -> 99.9586 %RH
        Case{0xD900, 99.9586f});
    CAPTURE(testCase.humidityTicks);

    SHT4xClass sensor;
    REQUIRE(measure(sensor, testCase.humidityTicks));
    REQUIRE(sensor.getHumidity() == Approx(testCase.humidity).margin(0.001));
    REQUIRE(sensor.getTemperature() == Approx(25.f).margin(0.001));
}

TEST_CASE("I2C SHT4x measureHighPrecision limits the humidity to 0...100 %RH", "[i2c][sht4x]")
{
    struct Case
    {
        uint16_t humidityTicks;
        float humidity;
    };

    // The formula gives -6 ... 119 %RH; values below 0 %RH and above 100 %RH are not physical, the data sheet
    // (section 4.6) recommends to limit them to 0 %RH and 100 %RH.
    const Case testCase = GENERATE(
        // 0x0000 = -6 %RH
        Case{0x0000, 0.f},
        // 0x0800 = 2048 -> -2.094 %RH
        Case{0x0800, 0.f},
        // 0xE000 = 57344 -> 103.377 %RH
        Case{0xE000, 100.f},
        // 0xFFFF -> 119 %RH
        Case{0xFFFF, 100.f});
    CAPTURE(testCase.humidityTicks);

    SHT4xClass sensor;
    REQUIRE(measure(sensor, testCase.humidityTicks));
    REQUIRE(sensor.getHumidity() == testCase.humidity);
    REQUIRE(sensor.getTemperature() == Approx(25.f).margin(0.001));
}

TEST_CASE("I2C SHT4x measureHighPrecision with a wrong CRC fails and clears the values", "[i2c][sht4x]")
{
    SHT4xClass sensor;
    REQUIRE(measure(sensor, 0x8000));
    REQUIRE(sensor.getHumidity() > 0.f);

    REQUIRE_FALSE(measure(sensor, 0x8000, false));
    REQUIRE(sensor.getHumidity() == 0.f);
    REQUIRE(sensor.getTemperature() == 0.f);
}
