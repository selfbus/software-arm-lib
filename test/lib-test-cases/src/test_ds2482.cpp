/**
 * Unit tests of the error paths of OneWireDS2482 (sblib/src/i2c/ds2482.cpp) with the host model of the I2C controller
 *
 * A failed I2C access gives a defined value and DS2482_ERROR_I2C in getError(), and waitOnBusy() ends at the first
 * failed access (with the retry of the I2C master) instead of reading the status up to 1000 times. The failures are
 * played by the model: the address is not acknowledged (Table 236 0x20) or the access stalls (SCL held, time limit).
 *
 * Simulated time: the model advances millis() before each presented state (setMillisPerState) and when it stalls
 * (setMillisPerStall). The time the driver sees depends on the scenario only.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "sblib/i2c/ds2482.h"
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

    // Time limit of the accesses in ds2482.cpp (I2C_TIMEOUT_MS); a stall advances the time by one millisecond more, so
    // the access times out at the first check
    constexpr uint32_t I2C_TIMEOUT_MS = I2cMaster::DEFAULT_TIMEOUT_MS;
    constexpr uint32_t STALL_MS = I2C_TIMEOUT_MS + 1;

    // Upper bound of waitOnBusy() after the start of a failed access, given in ds2482.cpp: access, bus recovery,
    // access, each ends at the latest one millisecond after the time limit, as a stall
    constexpr uint32_t RETRY_PARTS = 3;
    constexpr uint32_t FAILED_ACCESS_UPPER_BOUND_MS = RETRY_PARTS * STALL_MS;

    // Status register read: write 0xE1 0xF0, repeated START, read 1 byte (status 'value')
    std::vector<I2cModelStep> statusRead(const uint8_t value)
    {
        return {{STATUS_START_SENT, 0},           {STATUS_ADDRESS_WRITE_ACK, 0},   {STATUS_DATA_SENT_ACK, 0},
                {STATUS_DATA_SENT_ACK, 0},        {STATUS_REPEATED_START_SENT, 0}, {STATUS_ADDRESS_READ_ACK, 0},
                {STATUS_DATA_RECEIVED_NAK, value}};
    }
    const std::vector<std::string> STATUS_READ_BUS{"S",     "08:ADDR 30", "18:TX E1", "28:TX F0",
                                                   "28:Sr", "10:ADDR 31", "40:NACK",  "58:P"};

    // Status register read: SLA+W not acknowledged
    const std::vector<I2cModelStep> NAK_STEPS{{STATUS_START_SENT, 0}, {STATUS_ADDRESS_WRITE_NAK, 0}};
    const std::vector<std::string> NAK_BUS{"S", "08:ADDR 30", "20:P"};

    // Status register read: START sent, then no further state (SCL held); the I2C master times out, recovers the bus
    // (SDA is free, no pulse) and tries once more with the same result
    const std::vector<I2cModelStep> STALL_STEPS{
            {STATUS_START_SENT, 0}, {I2C_MODEL_STALL, 0}, {STATUS_START_SENT, 0}, {I2C_MODEL_STALL, 0}};

    void append(std::vector<I2cModelStep>& steps, const std::vector<I2cModelStep>& more, const size_t times = 1)
    {
        for (size_t i = 0; i < times; ++i)
        {
            steps.insert(steps.end(), more.begin(), more.end());
        }
    }

    struct Run
    {
        std::vector<std::string> bus;
        size_t stepsUsed = 0;
        bool overrun = false;
        uint32_t elapsedMs = 0;
        uint8_t error = 0;
        uint8_t result = 0;
    };

    enum class Call : uint8_t
    {
        WaitOnBusy,
        ReadStatus,
        ReadData,
        ReadConfig,
        WireWriteByte,
        SetActivePullup,
    };

    Run run(const std::vector<I2cModelStep>& steps, const Call call)
    {
        I2cBusModel::initMaster();

        OneWireDS2482 bridge(0);
        I2cBusModel model(steps);
        model.setMillisPerState(1);
        model.setMillisPerStall(STALL_MS);
        const uint32_t start = 0xFFFFFF00u;
        setMillis(start);
        model.start();
        Run outcome;
        switch (call)
        {
            case Call::WaitOnBusy:
                outcome.result = bridge.waitOnBusy();
                break;
            case Call::ReadStatus:
                outcome.result = bridge.readStatus();
                break;
            case Call::ReadData:
                outcome.result = bridge.readData();
                break;
            case Call::ReadConfig:
                outcome.result = bridge.readConfig();
                break;
            case Call::WireWriteByte:
                bridge.wireWriteByte(0xCC);
                break;
            case Call::SetActivePullup:
                bridge.setActivePullup();
                break;
        }
        outcome.elapsedMs = millis() - start;
        const bool idle = model.waitIdle();
        model.stop();
        REQUIRE(idle);
        outcome.bus = model.busActions();
        outcome.stepsUsed = model.stepsUsed();
        outcome.overrun = model.overrun();
        outcome.error = bridge.getError();
        return outcome;
    }
} // namespace

TEST_CASE("I2C DS2482 waitOnBusy polls the status until the busy bit is clear", "[i2c][ds2482]")
{
    // Busy twice, then not busy with the presence bit (PPD) set: the status read is the same three times
    std::vector<I2cModelStep> steps = statusRead(DS2482_STATUS_BUSY);
    append(steps, statusRead(DS2482_STATUS_BUSY));
    append(steps, statusRead(DS2482_STATUS_PPD));

    const Run outcome = run(steps, Call::WaitOnBusy);

    REQUIRE(outcome.result == DS2482_STATUS_PPD);
    REQUIRE(outcome.error == 0);
    REQUIRE(outcome.stepsUsed == steps.size());
    REQUIRE_FALSE(outcome.overrun);
    std::vector<std::string> expected;
    for (int i = 0; i < 3; ++i)
    {
        expected.insert(expected.end(), STATUS_READ_BUS.begin(), STATUS_READ_BUS.end());
    }
    REQUIRE(outcome.bus == expected);
}

TEST_CASE("I2C DS2482 reads give 0xFF and DS2482_ERROR_I2C if the address is not acknowledged", "[i2c][ds2482]")
{
    const Call call = GENERATE(Call::ReadStatus, Call::ReadData, Call::ReadConfig);

    const Run outcome = run(NAK_STEPS, call);

    REQUIRE(outcome.result == 0xFF);
    REQUIRE(outcome.error == DS2482_ERROR_I2C);
    REQUIRE(outcome.stepsUsed == NAK_STEPS.size());
    REQUIRE_FALSE(outcome.overrun);
    REQUIRE(outcome.bus == NAK_BUS);
}

TEST_CASE("I2C DS2482 read gives 0xFF and DS2482_ERROR_I2C if the access stalls", "[i2c][ds2482]")
{
    const Run outcome = run(STALL_STEPS, Call::ReadStatus);

    REQUIRE(outcome.result == 0xFF);
    REQUIRE(outcome.error == DS2482_ERROR_I2C);
    REQUIRE(outcome.stepsUsed == STALL_STEPS.size());
    REQUIRE_FALSE(outcome.overrun);
}

TEST_CASE("I2C DS2482 waitOnBusy ends at the first access that is not acknowledged", "[i2c][ds2482]")
{
    // The failed access, then more status reads that a loop going on would use
    std::vector<I2cModelStep> steps = NAK_STEPS;
    append(steps, statusRead(DS2482_STATUS_BUSY), 5);

    const Run outcome = run(steps, Call::WaitOnBusy);

    // No flag set: neither presence nor short nor a bit read
    REQUIRE(outcome.result == 0x00);
    REQUIRE(outcome.error == DS2482_ERROR_I2C);
    REQUIRE(outcome.stepsUsed == NAK_STEPS.size());
    REQUIRE_FALSE(outcome.overrun);
    REQUIRE(outcome.bus == NAK_BUS);
    // Two states (START, NOT ACK) of 1 ms each
    REQUIRE(outcome.elapsedMs == 2);
}

TEST_CASE("I2C DS2482 waitOnBusy ends at the first access that stalls", "[i2c][ds2482]")
{
    // The access that stalls twice (time limit, bus recovery, time limit), then more status reads
    std::vector<I2cModelStep> steps = STALL_STEPS;
    append(steps, statusRead(DS2482_STATUS_BUSY), 5);

    const Run outcome = run(steps, Call::WaitOnBusy);

    REQUIRE(outcome.result == 0x00);
    REQUIRE(outcome.error == DS2482_ERROR_I2C);
    REQUIRE(outcome.stepsUsed == STALL_STEPS.size());
    REQUIRE_FALSE(outcome.overrun);
    // Each of the two accesses takes 1 ms (START) + STALL_MS, the bus recovery takes no time (SDA free)
    REQUIRE(outcome.elapsedMs == 2 * (1 + STALL_MS));
    REQUIRE(outcome.elapsedMs <= FAILED_ACCESS_UPPER_BOUND_MS);
}

TEST_CASE("I2C DS2482 waitOnBusy ends at an error after busy reads", "[i2c][ds2482]")
{
    // Reads with busy, then the access that is not acknowledged, then a read that would end the loop
    constexpr size_t BUSY_READS = 2;
    const std::vector<I2cModelStep> busyRead = statusRead(DS2482_STATUS_BUSY);
    std::vector<I2cModelStep> steps;
    append(steps, busyRead, BUSY_READS);
    append(steps, NAK_STEPS);
    append(steps, statusRead(0x00));

    const Run outcome = run(steps, Call::WaitOnBusy);

    REQUIRE(outcome.result == 0x00);
    REQUIRE(outcome.error == DS2482_ERROR_I2C);
    REQUIRE(outcome.stepsUsed == (BUSY_READS * busyRead.size()) + NAK_STEPS.size());
    REQUIRE_FALSE(outcome.overrun);
}

TEST_CASE("I2C DS2482 write that is not acknowledged sets DS2482_ERROR_I2C", "[i2c][ds2482]")
{
    // wireWriteByte(0xCC): waitOnBusy() reads the status (not busy), then the write of 0xA5 0xCC is not acknowledged
    std::vector<I2cModelStep> steps = statusRead(0x00);
    append(steps, NAK_STEPS);

    const Run outcome = run(steps, Call::WireWriteByte);

    REQUIRE(outcome.error == DS2482_ERROR_I2C);
    REQUIRE(outcome.stepsUsed == steps.size());
    REQUIRE_FALSE(outcome.overrun);
    std::vector<std::string> expected = STATUS_READ_BUS;
    expected.insert(expected.end(), NAK_BUS.begin(), NAK_BUS.end());
    REQUIRE(outcome.bus == expected);
}

TEST_CASE("I2C DS2482 an I2C error stays set when the configuration check fails", "[i2c][ds2482]")
{
    // setActivePullup(): readConfig() is not acknowledged (0xFF), writeConfig(0xFF) writes after waitOnBusy() (status
    // not busy), then readConfig() gives 0x01, which differs from 0xFF: DS2482_ERROR_CONFIG on top of the I2C error
    std::vector<I2cModelStep> steps = NAK_STEPS;
    append(steps, statusRead(0x00));
    append(steps, {{STATUS_START_SENT, 0},
                   {STATUS_ADDRESS_WRITE_ACK, 0},
                   {STATUS_DATA_SENT_ACK, 0},
                   {STATUS_DATA_SENT_ACK, 0}});
    append(steps, statusRead(0x01));

    const Run outcome = run(steps, Call::SetActivePullup);

    REQUIRE(outcome.error == (DS2482_ERROR_I2C | DS2482_ERROR_CONFIG));
    REQUIRE(outcome.stepsUsed == steps.size());
    REQUIRE_FALSE(outcome.overrun);
    const std::vector<std::string> writeBus{"S", "08:ADDR 30", "18:TX D2", "28:TX FF", "28:P"};
    const std::vector<std::string> configReadBus{"S",     "08:ADDR 30", "18:TX E1", "28:TX C3",
                                                 "28:Sr", "10:ADDR 31", "40:NACK",  "58:P"};
    std::vector<std::string> expected = NAK_BUS;
    expected.insert(expected.end(), STATUS_READ_BUS.begin(), STATUS_READ_BUS.end());
    expected.insert(expected.end(), writeBus.begin(), writeBus.end());
    expected.insert(expected.end(), configReadBus.begin(), configReadBus.end());
    REQUIRE(outcome.bus == expected);
}
