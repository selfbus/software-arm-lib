/**
 * Unit tests of the error paths of CCS811Class (sblib/src/i2c/CCS811.cpp) with the host model of the I2C controller
 *
 * readStatus(), getBaseline() and readErrorID() give a defined value after a failed I2C access (the status 0, the
 * baseline 0, the error ID 0xFF) and the bus sequence of the successful access is fixed. The failures are played by
 * the model: the address is not acknowledged (Table 236 0x20) or the access stalls (SCL held, time limit).
 *
 * Simulated time: the model advances millis() before each presented state (setMillisPerState) and when it stalls
 * (setMillisPerStall). The time the driver sees depends on the scenario only.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "sblib/i2c/CCS811.h"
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

    // A stall advances the time by one millisecond more than the time limit of the access, so it times out at once
    constexpr uint32_t STALL_MS = I2cMaster::DEFAULT_TIMEOUT_MS + 1;

    // A failed access with retry: access, bus recovery, access (i2c_master.h), each ends at the latest one
    // millisecond after the time limit, as a stall
    constexpr uint32_t RETRY_PARTS = 3;
    constexpr uint32_t FAILED_ACCESS_UPPER_BOUND_MS = RETRY_PARTS * STALL_MS;

    // Access not acknowledged at SLA+W (address 0x5A: 0xB4)
    const std::vector<I2cModelStep> NAK_STEPS{{STATUS_START_SENT, 0}, {STATUS_ADDRESS_WRITE_NAK, 0}};
    const std::vector<std::string> NAK_BUS{"S", "08:ADDR B4", "20:P"};

    // START sent, then no further state (SCL held); the I2C master times out, recovers the bus (SDA is free, no
    // pulse) and tries once more with the same result
    const std::vector<I2cModelStep> STALL_STEPS{
            {STATUS_START_SENT, 0}, {I2C_MODEL_STALL, 0}, {STATUS_START_SENT, 0}, {I2C_MODEL_STALL, 0}};

    enum class Call : uint8_t
    {
        ReadStatus,
        GetBaseline,
        ReadErrorId,
    };

    // Value after a failed access: status 0, baseline 0, error ID 0xFF
    uint16_t expectedAfterError(const Call call)
    {
        if (call == Call::ReadErrorId)
        {
            return 0xFF;
        }
        return 0;
    }

    struct Run
    {
        std::vector<std::string> bus;
        size_t stepsUsed = 0;
        bool overrun = false;
        uint32_t elapsedMs = 0;
        uint16_t result = 0;
    };

    Run run(const std::vector<I2cModelStep>& steps, const Call call)
    {
        I2cBusModel::initMaster();

        CCS811Class sensor;
        I2cBusModel model(steps);
        model.setMillisPerState(1);
        model.setMillisPerStall(STALL_MS);
        const uint32_t start = 0xFFFFFF00u;
        setMillis(start);
        model.start();
        Run outcome;
        switch (call)
        {
            case Call::ReadStatus:
                outcome.result = static_cast<uint8_t>(sensor.readStatus());
                break;
            case Call::GetBaseline:
                outcome.result = sensor.getBaseline();
                break;
            case Call::ReadErrorId:
                // Status with the ERROR bit set: the error ID is returned
                outcome.result = static_cast<uint8_t>(sensor.readErrorID(0x01));
                break;
        }
        outcome.elapsedMs = millis() - start;
        const bool idle = model.waitIdle();
        model.stop();
        REQUIRE(idle);
        outcome.bus = model.busActions();
        outcome.stepsUsed = model.stepsUsed();
        outcome.overrun = model.overrun();
        return outcome;
    }
} // namespace

TEST_CASE("I2C CCS811 readStatus reads the STATUS register", "[i2c][ccs811]")
{
    // Write 0x00, repeated START, read 1 byte: FW_MODE, APP_VALID and DATA_READY set
    const std::vector<I2cModelStep> steps{{STATUS_START_SENT, 0},       {STATUS_ADDRESS_WRITE_ACK, 0},
                                          {STATUS_DATA_SENT_ACK, 0},    {STATUS_REPEATED_START_SENT, 0},
                                          {STATUS_ADDRESS_READ_ACK, 0}, {STATUS_DATA_RECEIVED_NAK, 0x98}};

    const Run outcome = run(steps, Call::ReadStatus);

    REQUIRE(outcome.result == 0x98);
    REQUIRE(outcome.stepsUsed == steps.size());
    REQUIRE_FALSE(outcome.overrun);
    REQUIRE(outcome.bus ==
            std::vector<std::string>{"S", "08:ADDR B4", "18:TX 00", "28:Sr", "10:ADDR B5", "40:NACK", "58:P"});
}

TEST_CASE("I2C CCS811 getBaseline reads the BASELINE register", "[i2c][ccs811]")
{
    // Write 0x11, repeated START, read 2 bytes
    const std::vector<I2cModelStep> steps{{STATUS_START_SENT, 0},          {STATUS_ADDRESS_WRITE_ACK, 0},
                                          {STATUS_DATA_SENT_ACK, 0},       {STATUS_REPEATED_START_SENT, 0},
                                          {STATUS_ADDRESS_READ_ACK, 0},    {STATUS_DATA_RECEIVED_ACK, 0x12},
                                          {STATUS_DATA_RECEIVED_NAK, 0x34}};

    const Run outcome = run(steps, Call::GetBaseline);

    REQUIRE(outcome.result == 0x1234);
    REQUIRE(outcome.stepsUsed == steps.size());
    REQUIRE_FALSE(outcome.overrun);
    REQUIRE(outcome.bus == std::vector<std::string>{"S", "08:ADDR B4", "18:TX 11", "28:Sr", "10:ADDR B5", "40:ACK",
                                                    "50:NACK", "58:P"});
}

TEST_CASE("I2C CCS811 readErrorID reads the ERROR_ID register", "[i2c][ccs811]")
{
    // Write 0xE0, repeated START, read 1 byte: HEATER_FAULT
    const std::vector<I2cModelStep> steps{{STATUS_START_SENT, 0},       {STATUS_ADDRESS_WRITE_ACK, 0},
                                          {STATUS_DATA_SENT_ACK, 0},    {STATUS_REPEATED_START_SENT, 0},
                                          {STATUS_ADDRESS_READ_ACK, 0}, {STATUS_DATA_RECEIVED_NAK, 0x10}};

    const Run outcome = run(steps, Call::ReadErrorId);

    REQUIRE(outcome.result == 0x10);
    REQUIRE(outcome.stepsUsed == steps.size());
    REQUIRE_FALSE(outcome.overrun);
    REQUIRE(outcome.bus ==
            std::vector<std::string>{"S", "08:ADDR B4", "18:TX E0", "28:Sr", "10:ADDR B5", "40:NACK", "58:P"});
}

TEST_CASE("I2C CCS811 reads give the defined value if the address is not acknowledged", "[i2c][ccs811]")
{
    const Call call = GENERATE(Call::ReadStatus, Call::GetBaseline, Call::ReadErrorId);
    const uint16_t expected = expectedAfterError(call);

    const Run outcome = run(NAK_STEPS, call);

    REQUIRE(outcome.result == expected);
    REQUIRE(outcome.stepsUsed == NAK_STEPS.size());
    REQUIRE_FALSE(outcome.overrun);
    REQUIRE(outcome.bus == NAK_BUS);
}

TEST_CASE("I2C CCS811 reads give the defined value if the access stalls", "[i2c][ccs811]")
{
    const Call call = GENERATE(Call::ReadStatus, Call::GetBaseline, Call::ReadErrorId);
    const uint16_t expected = expectedAfterError(call);

    const Run outcome = run(STALL_STEPS, call);

    REQUIRE(outcome.result == expected);
    REQUIRE(outcome.stepsUsed == STALL_STEPS.size());
    REQUIRE_FALSE(outcome.overrun);
    // Each of the two accesses takes 1 ms (START) + STALL_MS, the bus recovery takes no time (SDA free)
    REQUIRE(outcome.elapsedMs == 2 * (1 + STALL_MS));
    REQUIRE(outcome.elapsedMs <= FAILED_ACCESS_UPPER_BOUND_MS);
}
