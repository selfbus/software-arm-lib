/**
 * Unit tests of the I2C master driver (sblib/src/i2c_master.cpp with the transport sblib/src/lpc11xx/i2c_master.cpp)
 * with the host model of the I2C controller (cpu-emu/i2c_bus_model.h)
 *
 * The shared cases (test/common/i2c_master_cases.h) run against the model. The adapter turns each case into status
 * codes (UM10398 Table 236/237/242) and checks, besides the shared expectation, the bus actions and the control
 * register writes of the LPC111x. The other cases check what no shared case shows: init(), a status code outside the
 * master tables, the time limit of the header, the forced access without a START, and the pins and the controller
 * around the bus recovery (cpu-emu/i2c_line_model.h).
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "sblib/i2c_master.h"
#include "sblib/platform.h"
#include "sblib/timer.h"
#include "i2c_bus_model.h"
#include "i2c_line_model.h"
#include "system_time_simulator.h"
#include "wait_hook.h"
#include "../../common/i2c_master_cases.h"
#include <catch.hpp>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace
{
    namespace cases = i2c_master_cases;
    using namespace i2c_emu_registers;

    void initMaster(const I2cMasterSpeed speed = I2cMasterSpeed::Standard100kHz)
    {
        I2cBusModel::resetRegisters();
        LPC_GPIO0->DATA = PIN_SCL_Msk | PIN_SDA_Msk; // both lines high (pull-ups)
        LPC_GPIO0->DIR = 0;
        i2cMaster.init(speed);
    }
} // namespace

TEST_CASE("I2C master init: pins, clock and controller", "[i2c][i2c_master]")
{
    SECTION("100 kHz")
    {
        initMaster(I2cMasterSpeed::Standard100kHz);
        REQUIRE((LPC_IOCON->PIO0_4 & (IOCON_FUNC_Msk | IOCON_I2C_MODE_Msk)) ==
                (IOCON_FUNC_I2C | IOCON_I2C_MODE_STANDARD_FAST));
        REQUIRE((LPC_IOCON->PIO0_5 & (IOCON_FUNC_Msk | IOCON_I2C_MODE_Msk)) ==
                (IOCON_FUNC_I2C | IOCON_I2C_MODE_STANDARD_FAST));
        REQUIRE((LPC_SYSCON->SYSAHBCLKCTRL & SYS_AHB_CLK_CTRL_I2C) != 0);
        REQUIRE((LPC_SYSCON->PRESETCTRL & PRESET_CTRL_I2C_RST_N) != 0);
        // 48 MHz / 100 kHz = 480 = SCLH + SCLL (Table 226)
        REQUIRE(LPC_I2C->SCLH == 240);
        REQUIRE(LPC_I2C->SCLL == 240);
        REQUIRE(LPC_I2C->CONCLR == (CON_AA | CON_SI | CON_STA | CON_I2EN));
        REQUIRE(LPC_I2C->CONSET == CON_I2EN);
    }

    SECTION("400 kHz")
    {
        initMaster(I2cMasterSpeed::Fast400kHz);
        // 48 MHz / 400 kHz = 120, LOW period longer than HIGH period
        REQUIRE(LPC_I2C->SCLH == 40);
        REQUIRE(LPC_I2C->SCLL == 80);
    }

    SECTION("I2CMODE Fast-mode Plus before: Standard mode/Fast-mode after init()")
    {
        // The driver has 100 kHz and 400 kHz only (I2cMasterSpeed): I2CMODE 0x0 (Table 116/117)
        I2cBusModel::resetRegisters();
        LPC_IOCON->PIO0_4 = IOCON_I2C_MODE_FAST_PLUS;
        LPC_IOCON->PIO0_5 = IOCON_I2C_MODE_FAST_PLUS;
        i2cMaster.init(I2cMasterSpeed::Standard100kHz);
        REQUIRE((LPC_IOCON->PIO0_4 & IOCON_I2C_MODE_Msk) == IOCON_I2C_MODE_STANDARD_FAST);
        REQUIRE((LPC_IOCON->PIO0_5 & IOCON_I2C_MODE_Msk) == IOCON_I2C_MODE_STANDARD_FAST);
    }
}

TEST_CASE("I2C master status code outside Table 236 and 237", "[i2c][i2c_master]")
{
    // 0x68 is a slave receiver state (Table 240), no master state; i2c_master.h: BusError for an unexpected state
    constexpr uint8_t STATUS_SLAVE_ADDRESSED_AFTER_ARBITRATION = 0x68;
    initMaster();
    I2cBusModel model({{STATUS_START_SENT, 0}, {STATUS_SLAVE_ADDRESSED_AFTER_ARBITRATION, 0}});
    model.start();
    REQUIRE(i2cMaster.write(cases::SLAVE_ADDRESS, cases::TX_BYTES, 1) == I2cMasterResult::BusError);
}

TEST_CASE("I2C master time limit of 1 ms", "[i2c][i2c_master]")
{
    // i2c_master.h: InvalidParameter for a time limit below 2 ms. The shared cases take the limit from MIN_TIMEOUT_MS,
    // this case the value of the header. The time runs, so a call taken as valid ends with Timeout.
    initMaster();
    SystemTimeSimulator time(1);
    time.start();
    REQUIRE(i2cMaster.write(cases::SLAVE_ADDRESS, cases::TX_BYTES, 1, 1) == I2cMasterResult::InvalidParameter);
}

namespace
{
    /// Simulated time of a shared case: one millisecond per wait of the driver whenever tick() is true
    std::unique_ptr<WaitHook> runTime(std::function<bool()> tick)
    {
        return std::make_unique<WaitHook>(
                [tick = std::move(tick)](bool)
                {
                    if (tick())
                    {
                        setMillis(millis() + 1);
                    }
                    return false;
                });
    }

    /// Status codes of the receive part: Table 237 0x40, 0x50 for every byte but the last, 0x58 for the last
    void appendRead(std::vector<I2cModelStep>& steps, const uint32_t length, const cases::Bus bus)
    {
        if (bus == cases::Bus::ReadAddressNak)
        {
            steps.push_back({STATUS_ADDRESS_READ_NAK, 0});
            return;
        }
        steps.push_back({STATUS_ADDRESS_READ_ACK, 0});
        if (bus == cases::Bus::SclStretchedRead)
        {
            steps.push_back({I2C_MODEL_STALL, 0});
            return;
        }
        for (uint32_t i = 0; i < length; ++i)
        {
            uint8_t status = STATUS_DATA_RECEIVED_NAK;
            if ((i + 1) < length)
            {
                status = STATUS_DATA_RECEIVED_ACK;
            }
            steps.push_back({status, cases::RX_BYTES[i]});
        }
    }

    /// Status code of the address that is not acknowledged: SLA+R of read() (Table 237), else SLA+W (Table 236)
    uint8_t addressNakStatus(const cases::Case& c)
    {
        if (c.call == cases::Call::Read)
        {
            return STATUS_ADDRESS_READ_NAK;
        }
        return STATUS_ADDRESS_WRITE_NAK;
    }

    /// Status codes of one transfer attempt (Table 236/237/242)
    void appendAttempt(std::vector<I2cModelStep>& steps, const cases::Case& c, const cases::Bus bus)
    {
        if (bus == cases::Bus::BusBusy)
        {
            // No START until the forced access (15.10.6.3), then the transfer
            steps.push_back({I2C_MODEL_BUS_BUSY, 0});
            appendAttempt(steps, c, cases::Bus::Ack);
            return;
        }
        steps.push_back({STATUS_START_SENT, 0});
        if (bus == cases::Bus::AddressNak)
        {
            steps.push_back({addressNakStatus(c), 0});
            return;
        }
        if (bus == cases::Bus::SclStretched)
        {
            steps.push_back({I2C_MODEL_STALL, 0});
            return;
        }
        if (bus == cases::Bus::ArbitrationLost)
        {
            steps.push_back({STATUS_ARBITRATION_LOST, 0});
            return;
        }
        if (bus == cases::Bus::BusError)
        {
            steps.push_back({STATUS_BUS_ERROR, 0});
            return;
        }
        if (c.call == cases::Call::Read)
        {
            appendRead(steps, c.rxLength, bus);
            return;
        }
        steps.push_back({STATUS_ADDRESS_WRITE_ACK, 0});
        if (bus == cases::Bus::DataNak)
        {
            for (uint32_t i = 0; i < c.nakAt; ++i)
            {
                steps.push_back({STATUS_DATA_SENT_ACK, 0});
            }
            steps.push_back({STATUS_DATA_SENT_NAK, 0});
            return;
        }
        for (uint32_t i = 0; i < c.txLength; ++i)
        {
            steps.push_back({STATUS_DATA_SENT_ACK, 0});
        }
        if (c.call == cases::Call::WriteRead)
        {
            steps.push_back({STATUS_REPEATED_START_SENT, 0});
            appendRead(steps, c.rxLength, bus);
        }
    }

    /**
     * @brief Bus actions of the LPC111x per shared case (notation of I2cBusModel::busActions()): the action the driver
     *        takes in each state of Table 236 (master transmitter), Table 237 (master receiver) and Table 242.
     */
    const std::map<std::string, std::string> LPC_BUS{
        {"write two bytes", "S, 08:ADDR 46, 18:TX 01, 28:TX 10, 28:P"},
        {"read two bytes", "S, 08:ADDR 47, 40:ACK, 50:NACK, 58:P"},
        {"read one byte", "S, 08:ADDR 47, 40:NACK, 58:P"},
        {"writeRead with repeated START", "S, 08:ADDR 46, 18:TX 01, 28:Sr, 10:ADDR 47, 40:ACK, 50:NACK, 58:P"},
        {"write to the highest address", "S, 08:ADDR FE, 18:TX 01, 28:P"},
        {"write: address NAK", "S, 08:ADDR 46, 20:P"},
        {"read: address NAK", "S, 08:ADDR 47, 48:P"},
        {"writeRead: address NAK on SLA+W", "S, 08:ADDR 46, 20:P"},
        {"writeRead: address NAK on SLA+R", "S, 08:ADDR 46, 18:TX 01, 28:Sr, 10:ADDR 47, 48:P"},
        {"write: data NAK on the second byte", "S, 08:ADDR 46, 18:TX 01, 28:TX 10, 30:P"},
        {"write: data NAK on the first byte", "S, 08:ADDR 46, 18:TX 01, 30:P"},
        {"writeRead: data NAK, no read", "S, 08:ADDR 46, 18:TX 01, 30:P"},
        {"write: SCL stretched beyond the limit", "S, 08:ADDR 46"},
        {"write: SCL stretched, smallest limit", "S, 08:ADDR 46"},
        {"read: SCL stretched beyond the limit", "S, 08:ADDR 47"},
        {"writeRead: SCL stretched in the read", "S, 08:ADDR 46, 18:TX 01, 28:Sr, 10:ADDR 47, 40:ACK"},
        {"write: bus error", "S, 08:ADDR 46, 00:P"},
        {"write: arbitration lost", "S, 08:ADDR 46, 38:REL"},
        {"write: busy bus, forced access", "S, FORCE, 08:ADDR 46, 18:TX 01, 28:P"},
        {"retry: Ok, one attempt", "S, 08:ADDR 46, 18:TX 01, 28:TX 10, 28:P"},
        {"retry: Timeout, recovery, then Ok", "S, 08:ADDR 46, S, 08:ADDR 46, 18:TX 01, 28:P"},
        {"retry: Timeout twice, no third attempt", "S, 08:ADDR 47, S, 08:ADDR 47"},
        {"retry: writeRead Timeout in the read, recovery, then Ok",
         "S, 08:ADDR 46, 18:TX 01, 28:Sr, 10:ADDR 47, 40:ACK, S, 08:ADDR 46, 18:TX 01, 28:Sr, 10:ADDR 47, 40:ACK, "
         "50:NACK, 58:P"},
        {"retry: bus error, recovery, then Ok", "S, 08:ADDR 46, 00:P, S, 08:ADDR 46, 18:TX 01, 28:P"},
        {"retry: arbitration lost, then Ok", "S, 08:ADDR 46, 38:REL, S, 08:ADDR 46, 18:TX 01, 28:P"},
        {"retry: arbitration lost twice, no third attempt", "S, 08:ADDR 46, 38:REL, S, 08:ADDR 46, 38:REL"},
        {"retry: address NAK, no further attempt", "S, 08:ADDR 47, 48:P"},
        {"retry: writeRead address NAK on SLA+R, no further attempt",
         "S, 08:ADDR 46, 18:TX 01, 28:Sr, 10:ADDR 47, 48:P"},
        {"retry: data NAK, no further attempt", "S, 08:ADDR 46, 18:TX 01, 28:TX 10, 30:P"},
    };

    bool endsWith(const std::string& text, const std::string& end)
    {
        return (text.size() >= end.size()) && (text.compare(text.size() - end.size(), end.size(), end) == 0);
    }

    /**
     * @brief Check the control register writes of a transfer: before each START request CONCLR clears STA, SI and AA
     *        (master mode, 15.8.1, Table 232); CONCLR bit 4 is reserved and never written (Table 227).
     */
    void requireControlWrites(const std::vector<I2cModelRecord>& records)
    {
        constexpr uint32_t MASTER_MODE_CLEARED = CON_STA | CON_SI | CON_AA;
        for (const auto& record: records)
        {
            if ((record.status == I2C_MODEL_NO_STATE) && !record.forced)
            {
                REQUIRE((record.conclr & MASTER_MODE_CLEARED) == MASTER_MODE_CLEARED);
            }
            REQUIRE((record.conclr & CON_STO) == 0);
        }
    }

    /**
     * @brief Run a transfer case against the model of the controller.
     *
     * @details The model advances the time by the time limit when it stalls; one wait later the time runs one more
     *          millisecond. A driver that keeps the limit (elapsed() > limit) sees the limit itself once and ends 1 ms
     *          after it. While the bus is busy the time runs freely until the forced access.
     */
    void runTransfer(I2cMaster& master, const cases::Case& c, const cases::Expect& e, uint8_t* rx,
                     cases::Observed& observed)
    {
        std::vector<I2cModelStep> steps;
        for (const cases::Bus bus: c.attempts)
        {
            if (bus == cases::Bus::None)
            {
                break;
            }
            appendAttempt(steps, c, bus);
        }
        I2cBusModel model(steps);
        model.setMillisPerStall(c.timeoutMs);
        size_t stallSeenAt = 0;
        size_t tickedAt = 0;
        LPC_I2C->CONCLR = 0; // init() wrote these bits, each START request has to write them again
        model.start();
        auto time = runTime(
                [&]()
                {
                    const size_t used = model.stepsUsed();
                    if ((used == 0) || (used > steps.size()))
                    {
                        return false;
                    }
                    const uint8_t status = steps[used - 1].status;
                    if (status == I2C_MODEL_BUS_BUSY)
                    {
                        return true;
                    }
                    if ((status != I2C_MODEL_STALL) || (used == tickedAt))
                    {
                        return false;
                    }
                    if (used != stallSeenAt)
                    {
                        stallSeenAt = used; // the wait in which the stall began: the driver sees the limit itself
                        return false;
                    }
                    tickedAt = used;
                    return true;
                });
        const uint32_t start = millis();
        observed.result = cases::callMaster(master, c, rx);
        const uint32_t duration = millis() - start;
        time.reset();
        // i2c_master.h: Ok, AddressNak and DataNak return with the STOP sent; the hardware clears STO when the STOP
        // has been sent (15.7.1). A driver that waited for it leaves the model nothing to do.
        const size_t recordsAtReturn = model.records().size();
        const bool idle = model.waitIdle();
        model.stop();
        REQUIRE(idle);
        REQUIRE_FALSE(model.overrun());
        if (e.stop == cases::Stop::Yes)
        {
            REQUIRE(model.records().size() == recordsAtReturn);
        }
        requireControlWrites(model.records());

        std::string actions;
        for (const auto& action: model.busActions())
        {
            if (action == "S")
            {
                ++observed.attempts;
            }
            if (endsWith(action, ":Sr"))
            {
                observed.repeatedStart = true;
            }
            if (!actions.empty())
            {
                actions += ", ";
            }
            actions += action;
        }
        if (observed.attempts > 0)
        {
            const auto expected = LPC_BUS.find(c.name);
            INFO("case \"" << c.name << "\": bus " << actions);
            REQUIRE(expected != LPC_BUS.end());
            REQUIRE(actions == expected->second);
        }
        // A STOP on the bus: STO in a state other than 0x00 (Table 242: STO there sends no STOP)
        observed.stop = endsWith(actions, ":P") && !endsWith(actions, "00:P");
        observed.endedAtLimit = (duration == (c.timeoutMs + 1));
        if (c.firstAttempt() == cases::Bus::BusBusy)
        {
            // i2c_master.h: forced access if no START is possible within half the time limit (millis() in 1 ms steps)
            REQUIRE(duration >= (c.timeoutMs / 2));
            REQUIRE(duration <= ((c.timeoutMs / 2) + 1));
        }
        // resetController() writes CONCLR and CONSET last; every other end of a transfer leaves the model's CONSET
        // value (with its marker bit) or another driver value
        observed.resetAtEnd =
                (LPC_I2C->CONCLR == (CON_AA | CON_SI | CON_STA | CON_I2EN)) && (LPC_I2C->CONSET == CON_I2EN);
    }

    /// After the recovery: pins back to I2C as inputs, controller enabled (i2c_master.h, recoverBus())
    void requirePinsBackToI2c()
    {
        REQUIRE((LPC_IOCON->PIO0_4 & IOCON_FUNC_Msk) == IOCON_FUNC_I2C);
        REQUIRE((LPC_IOCON->PIO0_5 & IOCON_FUNC_Msk) == IOCON_FUNC_I2C);
        REQUIRE((LPC_GPIO0->DIR & (PIN_SCL_Msk | PIN_SDA_Msk)) == 0);
        REQUIRE(LPC_I2C->CONSET == CON_I2EN);
    }

    /**
     * @brief Run a recovery case against the model of the lines: the time runs freely while SCL is held.
     */
    void runRecovery(I2cMaster& master, const cases::Case& c, const cases::Expect& e, const I2cLineModel& lines,
                     uint8_t* rx, cases::Observed& observed)
    {
        std::unique_ptr<WaitHook> time;
        if (c.sclHeld)
        {
            time = runTime([]() { return true; });
        }
        const uint32_t start = millis();
        observed.result = cases::callMaster(master, c, rx);
        const uint32_t duration = millis() - start;
        time.reset();
        // The time runs freely here: after the limit, and at most once the limit later
        observed.endedAtLimit = (duration > c.timeoutMs) && (duration <= ((2 * c.timeoutMs) + 1));
        observed.stop = lines.stops() > 0;
        if (e.result != I2cMasterResult::InvalidParameter)
        {
            // Every way out of a recovery: Ok, BusError, Timeout
            requirePinsBackToI2c();
        }
    }

    /**
     * @brief Run a shared case against the models. The model of the lines (cpu-emu/i2c_line_model.h) holds SDA as the
     *        case says (sdaReleasedAfter, over all recovery runs of the call) and SCL if sclHeld is set; it counts the
     *        recovery runs, the clock pulses and the STOP of recoverBus().
     */
    cases::Observed runLpcCase(const cases::Case& c, const cases::Expect& e)
    {
        I2cMaster fresh;
        I2cMaster* master = &fresh;
        initMaster();
        if (c.initialized)
        {
            master = &i2cMaster;
        }
        else
        {
            I2cBusModel::resetRegisters();
        }

        const I2cLineModel lines(c.sdaReleasedAfter, c.sclHeld);

        uint8_t rx[sizeof(cases::RX_BYTES)]{};
        cases::Observed observed{};
        if (c.call == cases::Call::RecoverBus)
        {
            runRecovery(*master, c, e, lines, rx, observed);
        }
        else
        {
            runTransfer(*master, c, e, rx, observed);
        }
        observed.recoveries = lines.recoveries();
        observed.pulses = lines.pulses();
        observed.received = cases::receivedAll(rx, c.rxLength);
        return observed;
    }
} // namespace

TEST_CASE("I2C master shared cases on the LPC111x model", "[i2c][i2c_master][i2c_shared]")
{
    for (const auto& c: i2c_master_cases::CASES)
    {
        DYNAMIC_SECTION(c.name)
        {
            if (!c.lpc().mapped)
            {
                // The catalog gives the reason why the model cannot show the case
                INFO("case \"" << c.name << "\": " << c.lpc().source);
                REQUIRE(std::string(c.lpc().source).rfind("not mappable: ", 0) == 0);
            }
            else
            {
                i2c_master_cases::requireExpected(c, c.lpc(), runLpcCase(c, c.lpc()));
            }
        }
    }
}

TEST_CASE("I2C master forced access without a START", "[i2c][i2c_master]")
{
    // 15.10.6.3: the bus stays busy after the forced access as well; i2c_master.h: Timeout, controller reset to idle
    initMaster();
    I2cBusModel model({{I2C_MODEL_BUS_BUSY, 0}, {I2C_MODEL_STALL, 0}});
    model.start();
    const auto time = runTime([]() { return true; });
    REQUIRE(i2cMaster.write(cases::SLAVE_ADDRESS, cases::TX_BYTES, 1, cases::LIMIT) == I2cMasterResult::Timeout);
    REQUIRE(model.busActions() == std::vector<std::string>{"S", "FORCE"});
    REQUIRE(LPC_I2C->CONCLR == (CON_AA | CON_SI | CON_STA | CON_I2EN));
    REQUIRE(LPC_I2C->CONSET == CON_I2EN);
}

TEST_CASE("I2C master bus recovery: pins and controller", "[i2c][i2c_master]")
{
    // Result, pulses, STOP and the pins of each way out: shared cases "recovery: ..." (test/common/i2c_master_cases.h).
    // Here the controller while the pins are GPIOs and a slave that holds SDA again after the STOP.
    initMaster();

    SECTION("SDA free: controller off while the pins are GPIOs, no START, pins back to I2C")
    {
        const I2cLineModel lines(0);
        LPC_I2C->CONCLR = 0; // init() wrote I2EN, the recovery has to write it again
        bool gpioSeen = false;
        uint32_t conclrWhileGpio = 0;
        const WaitHook observer(
                [&](bool)
                {
                    if ((LPC_IOCON->PIO0_4 & IOCON_FUNC_Msk) == IOCON_FUNC_GPIO)
                    {
                        gpioSeen = true;
                        conclrWhileGpio |= LPC_I2C->CONCLR;
                    }
                    return false;
                });
        REQUIRE(i2cMaster.recoverBus() == I2cMasterResult::Ok);
        REQUIRE(gpioSeen);
        REQUIRE((conclrWhileGpio & CON_I2EN) != 0);
        REQUIRE(lines.starts() == 0);
        requirePinsBackToI2c();
    }

    SECTION("SDA low again after the STOP: BusError after a STOP, pins back to I2C")
    {
        // A slave that takes the clock of the STOP as one more bit still blocks the bus
        I2cLineModel lines(1);
        lines.holdSdaAfterStop();
        REQUIRE(i2cMaster.recoverBus() == I2cMasterResult::BusError);
        REQUIRE(lines.pulses() == 1);
        REQUIRE(lines.stops() == 1);
        requirePinsBackToI2c();
    }
}
