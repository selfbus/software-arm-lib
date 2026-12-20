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
