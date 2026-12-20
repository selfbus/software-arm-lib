/**
 * Unit tests of the register reads of Ds3231 (sblib/src/i2c/ds3231.cpp) with the host model of the I2C controller
 *
 * The DS3231 has the 7-bit slave address 1101000 = 0x68 (DS3231 data sheet, section "I2C Serial Data Bus"). A read
 * writes the register pointer, then reads from the pointer on (separate accesses, each with STOP).
 *
 * Simulated time: the model advances millis() before each presented state (setMillisPerState).
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "sblib/i2c/ds3231.h"
#include "sblib/i2c_master.h"
#include "sblib/platform.h"
#include "sblib/timer.h"
#include "i2c_bus_model.h"
#include <catch.hpp>
#include <string>
#include <vector>

namespace
{
    using namespace i2c_emu_registers;

    // Write the register pointer (address 0x68: 0xD0), STOP
    const std::vector<I2cModelStep> POINTER_WRITE_STEPS{
            {STATUS_START_SENT, 0}, {STATUS_ADDRESS_WRITE_ACK, 0}, {STATUS_DATA_SENT_ACK, 0}};

    // Read the bytes (address 0x68: 0xD1): all but the last acknowledged, STOP
    std::vector<I2cModelStep> readSteps(const std::vector<uint8_t>& bytes)
    {
        std::vector<I2cModelStep> steps = POINTER_WRITE_STEPS;
        steps.push_back({STATUS_START_SENT, 0});
        steps.push_back({STATUS_ADDRESS_READ_ACK, 0});
        for (size_t i = 0; i < bytes.size(); ++i)
        {
            uint8_t status = STATUS_DATA_RECEIVED_ACK;
            if (i + 1 == bytes.size())
            {
                status = STATUS_DATA_RECEIVED_NAK;
            }
            steps.push_back({status, bytes[i]});
        }
        return steps;
    }

    struct Run
    {
        std::vector<std::string> bus;
        size_t stepsUsed = 0;
        bool overrun = false;
    };

    // Run the call with the model; the model has to take all steps
    template <typename Function> Run run(const std::vector<I2cModelStep>& steps, Function call)
    {
        I2cBusModel::initMaster();

        I2cBusModel model(steps);
        model.setMillisPerState(1);
        setMillis(1000);
        model.start();
        call();
        const bool idle = model.waitIdle();
        model.stop();
        REQUIRE(idle);
        Run outcome;
        outcome.bus = model.busActions();
        outcome.stepsUsed = model.stepsUsed();
        outcome.overrun = model.overrun();
        return outcome;
    }
} // namespace

TEST_CASE("I2C DS3231 GetTime reads the time registers at address 0x68", "[i2c][ds3231]")
{
    // Registers 00h...02h (DS3231 data sheet, Figure 1): 56 s, 34 min, 12 h in BCD, 24 hour mode
    const std::vector<I2cModelStep> steps = readSteps({0x56, 0x34, 0x12});
    Ds3231 rtc;
    ds3231_time_t time{};
    bool result = false;

    const Run outcome = run(steps, [&] { result = rtc.GetTime(&time); });

    REQUIRE(result);
    REQUIRE(time.seconds == 56);
    REQUIRE(time.minutes == 34);
    REQUIRE(time.hours == 12);
    REQUIRE_FALSE(time.mode);
    REQUIRE(outcome.stepsUsed == steps.size());
    REQUIRE_FALSE(outcome.overrun);
    REQUIRE(outcome.bus == std::vector<std::string>{"S", "08:ADDR D0", "18:TX 00", "28:P", "S", "08:ADDR D1", "40:ACK",
                                                    "50:ACK", "50:NACK", "58:P"});
}

TEST_CASE("I2C DS3231 GetTemperature reads the two temperature registers", "[i2c][ds3231]")
{
    // Registers 11h (integer part) and 12h (bits 7:6, quarter degrees) (DS3231 data sheet, Temperature Registers):
    // 0x19 0x40 = 25.25 degree celsius. Exactly 2 bytes are read: the second is not acknowledged.
    const std::vector<I2cModelStep> steps = readSteps({0x19, 0x40});
    Ds3231 rtc;
    float temperature = 0.f;

    const Run outcome = run(steps, [&] { temperature = rtc.GetTemperature(); });

    REQUIRE(temperature == 25.25f);
    REQUIRE(outcome.stepsUsed == steps.size());
    REQUIRE_FALSE(outcome.overrun);
    REQUIRE(outcome.bus == std::vector<std::string>{"S", "08:ADDR D0", "18:TX 11", "28:P", "S", "08:ADDR D1", "40:ACK",
                                                    "50:NACK", "58:P"});
}

TEST_CASE("I2C DS3231 GetTemperature converts negative temperatures", "[i2c][ds3231]")
{
    struct Case
    {
        uint8_t msb;
        uint8_t lsb;
        float expected;
    };

    // The 10 bit value is in two's complement (DS3231 data sheet, Temperature Registers): 0xE7 0x00 = -25 degree
    // celsius, 0xFF 0xC0 = -1 + 0.75 = -0.25 degree celsius
    const Case testCase = GENERATE(Case{0xE7, 0x00, -25.f}, Case{0xFF, 0xC0, -0.25f}, Case{0x80, 0x00, -128.f});
    CAPTURE(testCase.msb, testCase.lsb);
    const std::vector<I2cModelStep> steps = readSteps({testCase.msb, testCase.lsb});
    Ds3231 rtc;
    float temperature = 0.f;

    run(steps, [&] { temperature = rtc.GetTemperature(); });

    REQUIRE(temperature == testCase.expected);
}
