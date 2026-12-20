/**
 * Unit tests of the compensation parameters of SGP4xClass::measureRawSignal() (sblib/src/i2c/SGP4x.cpp) with the host
 * model of the I2C controller
 *
 * measureRawSignal(relativeHumidity, temperature, true) writes the command 0x2619 with the humidity and the
 * temperature as 16 bit ticks, each followed by its CRC (SGP40 data sheet, Table 10). The test reads the written bytes
 * from the bus actions of the model. The sensor answers the read with two valid words (the answer is not checked).
 *
 * Simulated time: delay() advances millis() through __WFI() (wfiSystemTimeInc = 1).
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "sblib/i2c/SGP4x.h"
#include "sblib/i2c_master.h"
#include "sblib/platform.h"
#include "sblib/timer.h"
#include "i2c_bus_model.h"
#include <catch.hpp>
#include <limits>
#include <string>
#include <vector>

extern unsigned int wfiSystemTimeInc;

namespace
{
    using namespace i2c_emu_registers;

    // measureRawSignal: write 2 command bytes and 2 * 3 parameter bytes (address 0x59: 0xB2), then read 6 bytes
    // (address 0x59: 0xB3). The answer is two words 0x0000 with CRC 0x81 (polynomial 0x31, initial value 0xFF).
    const std::vector<I2cModelStep> MEASURE_STEPS{
            {STATUS_START_SENT, 0},           {STATUS_ADDRESS_WRITE_ACK, 0},    {STATUS_DATA_SENT_ACK, 0},
            {STATUS_DATA_SENT_ACK, 0},        {STATUS_DATA_SENT_ACK, 0},        {STATUS_DATA_SENT_ACK, 0},
            {STATUS_DATA_SENT_ACK, 0},        {STATUS_DATA_SENT_ACK, 0},        {STATUS_DATA_SENT_ACK, 0},
            {STATUS_DATA_SENT_ACK, 0},        {STATUS_ADDRESS_READ_ACK, 0},     {STATUS_DATA_RECEIVED_ACK, 0x00},
            {STATUS_DATA_RECEIVED_ACK, 0x00}, {STATUS_DATA_RECEIVED_ACK, 0x81}, {STATUS_DATA_RECEIVED_ACK, 0x00},
            {STATUS_DATA_RECEIVED_ACK, 0x00}, {STATUS_DATA_RECEIVED_NAK, 0x81}};

    // The bytes the driver wrote: the "TX xx" entries of the bus actions, as text "26 19 80 00 A2 66 66 93"
    std::string writtenBytes(const std::vector<std::string>& bus)
    {
        std::string bytes;
        for (const std::string& action: bus)
        {
            const size_t pos = action.find(":TX ");
            if (pos == std::string::npos)
            {
                continue;
            }
            if (!bytes.empty())
            {
                bytes += ' ';
            }
            bytes += action.substr(pos + 4);
        }
        return bytes;
    }

    std::string measure(const float relativeHumidity, const float temperature, const bool useCompensation)
    {
        I2cBusModel::initMaster();

        SGP4xClass sensor;
        I2cBusModel model(MEASURE_STEPS);
        setMillis(1000);
        wfiSystemTimeInc = 1;
        model.start();
        const SGP4xResult result = sensor.measureRawSignal(relativeHumidity, temperature, useCompensation);
        const bool idle = model.waitIdle();
        model.stop();
        wfiSystemTimeInc = 0;
        REQUIRE(idle);
        REQUIRE(result == SGP4xResult::success);
        REQUIRE(model.stepsUsed() == MEASURE_STEPS.size());
        return writtenBytes(model.busActions());
    }
} // namespace

TEST_CASE("I2C SGP4x measureRawSignal without compensation sends the default parameters", "[i2c][sgp4x]")
{
    // 50 %RH and 25 degree celsius: 0x8000 with CRC 0xA2, 0x6666 with CRC 0x93
    REQUIRE(measure(0.f, 0.f, false) == "26 19 80 00 A2 66 66 93");
}

TEST_CASE("I2C SGP4x measureRawSignal converts the compensation parameters to ticks", "[i2c][sgp4x]")
{
    struct Case
    {
        float relativeHumidity;
        float temperature;
        const char* expected;
    };

    const Case testCase = GENERATE(
        // The ticks are rounded: 50 * 65535 / 100 = 32767.5 -> 0x8000 (CRC 0xA2), the temperature is exact:
        // (25 + 45) * 65535 / 175 = 0x6666 (CRC 0x93)
        Case{50.f, 25.f, "26 19 80 00 A2 66 66 93"},
        // Truncating would give a different tick: 10 %RH = 6553.5 -> 0x199A (CRC 0xCE, truncated 0x1999)
        Case{10.f, 25.f, "26 19 19 9A CE 66 66 93"},
        // 20 degree celsius = 24341.57 -> 0x5F16 (CRC 0x1A, truncated 0x5F15)
        Case{50.f, 20.f, "26 19 80 00 A2 5F 16 1A"},
        // Lower limits (SGP40 data sheet, Table 10): 0 %RH and -45 degree celsius are 0x0000 (CRC 0x81)
        Case{0.f, -45.f, "26 19 00 00 81 00 00 81"},
        // Upper limits: 100 %RH and 130 degree celsius are 0xFFFF (CRC 0xAC)
        Case{100.f, 130.f, "26 19 FF FF AC FF FF AC"});
    CAPTURE(testCase.relativeHumidity, testCase.temperature);

    REQUIRE(measure(testCase.relativeHumidity, testCase.temperature, true) == testCase.expected);
}

TEST_CASE("I2C SGP4x measureRawSignal limits the compensation parameters before the conversion", "[i2c][sgp4x]")
{
    struct Case
    {
        float relativeHumidity;
        float temperature;
        const char* expected;
    };

    // Without the limit the conversion of a float outside of 0...65535 to uint16_t is undefined; on x64 it wraps
    // around (e.g. -6 %RH gives 0xF0A4, 119 %RH gives 0x30A2, -50 degree celsius gives 0xF8B0, 150 degree celsius
    // gives 0x1D40)
    const Case testCase = GENERATE(
        // The SHT4x gives -6 ... 119 %RH
        Case{-6.f, 25.f, "26 19 00 00 81 66 66 93"}, Case{119.f, 25.f, "26 19 FF FF AC 66 66 93"},
        Case{50.f, -50.f, "26 19 80 00 A2 00 00 81"}, Case{50.f, 150.f, "26 19 80 00 A2 FF FF AC"},
        Case{-6.f, -50.f, "26 19 00 00 81 00 00 81"}, Case{119.f, 150.f, "26 19 FF FF AC FF FF AC"});
    CAPTURE(testCase.relativeHumidity, testCase.temperature);

    REQUIRE(measure(testCase.relativeHumidity, testCase.temperature, true) == testCase.expected);
}

TEST_CASE("I2C SGP4x measureRawSignal limits NaN and infinity of the compensation parameters", "[i2c][sgp4x]")
{
    struct Case
    {
        float relativeHumidity;
        float temperature;
        const char* expected;
    };

    constexpr float NOT_A_NUMBER = std::numeric_limits<float>::quiet_NaN();
    constexpr float POSITIVE_INFINITY = std::numeric_limits<float>::infinity();

    // The driver gives NaN the lower limit (0 %RH, -45 degree celsius: 0x0000 with CRC 0x81) and +-infinity the
    // nearest limit (+infinity: 0xFFFF with CRC 0xAC). All comparisons with NaN are false, so a limit written as
    // "if (x < min)" would let NaN through to the undefined conversion to uint16_t.
    const Case testCase = GENERATE(
        // The other value is in the normal range (50 %RH: 0x8000, 25 degree celsius: 0x6666)
        Case{NOT_A_NUMBER, 25.f, "26 19 00 00 81 66 66 93"},
        Case{-POSITIVE_INFINITY, 25.f, "26 19 00 00 81 66 66 93"},
        Case{POSITIVE_INFINITY, 25.f, "26 19 FF FF AC 66 66 93"},
        Case{50.f, NOT_A_NUMBER, "26 19 80 00 A2 00 00 81"},
        Case{50.f, -POSITIVE_INFINITY, "26 19 80 00 A2 00 00 81"},
        Case{50.f, POSITIVE_INFINITY, "26 19 80 00 A2 FF FF AC"},
        // Both values are not usable
        Case{NOT_A_NUMBER, NOT_A_NUMBER, "26 19 00 00 81 00 00 81"},
        Case{-POSITIVE_INFINITY, POSITIVE_INFINITY, "26 19 00 00 81 FF FF AC"},
        Case{POSITIVE_INFINITY, -POSITIVE_INFINITY, "26 19 FF FF AC 00 00 81"});
    CAPTURE(testCase.relativeHumidity, testCase.temperature);

    REQUIRE(measure(testCase.relativeHumidity, testCase.temperature, true) == testCase.expected);
}
