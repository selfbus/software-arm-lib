/**
 * Host model of the LPC111x I2C-bus controller in master mode, see i2c_bus_model.h
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "i2c_bus_model.h"
#include "LPC11xx.h"
#include "sblib/timer.h"
#include <catch.hpp>
#include <cstdio>
#include <stdexcept>

namespace
{
    using namespace i2c_emu_registers;

    // Control register bits the model keeps (UM10398 Table 220 and Table 227)
    constexpr uint32_t CON_MASK = CON_AA | CON_SI | CON_STO | CON_STA | CON_I2EN;

    // Marks values written by the model (reserved bits, Table 220 and Table 222)
    constexpr uint32_t CONSET_MODEL_MARKER = 1u << 31;
    constexpr uint32_t DAT_MODEL_MARKER = 0xA5A50000u;
    constexpr uint32_t DAT_DRIVER_MASK = 0xFFFF0000u;

    void writeStat(const uint32_t value)
    {
        // STAT is read-only for the driver (__I), the model is the hardware
        *const_cast<volatile uint32_t*>(&_LPC_I2C.STAT) = value;
    }

    std::string hexByte(const uint32_t value)
    {
        char text[8];
        snprintf(text, sizeof(text), "%02X", static_cast<unsigned>(value & 0xFFu));
        return text;
    }

    /// @return "ADDR xx" in the START states, else "TX xx", for the byte the driver wrote to DAT
    std::string datAction(const I2cModelRecord& record)
    {
        if ((record.status == STATUS_START_SENT) || (record.status == STATUS_REPEATED_START_SENT))
        {
            return "ADDR " + hexByte(record.dat);
        }
        return "TX " + hexByte(record.dat);
    }

    /// @return "ACK" or "NACK" for the next received byte, by AA in the control bits
    std::string ackAction(const uint32_t control)
    {
        if ((control & CON_AA) != 0)
        {
            return "ACK";
        }
        return "NACK";
    }
} // namespace

void I2cBusModel::resetRegisters()
{
    _LPC_I2C.CONSET = 0;
    writeStat(I2C_MODEL_NO_STATE);
    _LPC_I2C.DAT = 0;
    _LPC_I2C.SCLH = SCL_COUNT_RESET;
    _LPC_I2C.SCLL = SCL_COUNT_RESET;
    _LPC_I2C.CONCLR = 0;
    _LPC_SYSCON.SYSAHBCLKCTRL &= ~SYS_AHB_CLK_CTRL_I2C;
    _LPC_SYSCON.PRESETCTRL &= ~PRESET_CTRL_I2C_RST_N;
    _LPC_IOCON.PIO0_4 = 0;
    _LPC_IOCON.PIO0_5 = 0;
}

void I2cBusModel::initMaster(const I2cMasterSpeed speed)
{
    resetRegisters();
    _LPC_GPIO0.DATA = PIN_SCL_Msk | PIN_SDA_Msk;
    _LPC_GPIO0.DIR = 0;
    i2cMaster.init(speed);
}

I2cBusModel::I2cBusModel(std::vector<I2cModelStep> steps)
    : scenario(std::move(steps)),
      nextStep(0),
      phase(Phase::Idle),
      lastStatus(I2C_MODEL_NO_STATE),
      control(0),
      overrunSeen(false),
      millisPerState(0),
      millisPerStall(0),
      running(false),
      idle(true),
      waits(0),
      millisAtStart(0)
{}

I2cBusModel::~I2cBusModel()
{
    stop();
}

void I2cBusModel::start()
{
    if (running)
    {
        return;
    }
    // CON keeps what the driver set during init (I2EN); CONSET carries the marker from now on
    control = _LPC_I2C.CONSET & CON_MASK & ~CON_SI;
    _LPC_I2C.CONSET = control | CONSET_MODEL_MARKER;
    _LPC_I2C.DAT = DAT_MODEL_MARKER;
    writeStat(I2C_MODEL_NO_STATE);
    running = true;
    waits = 0;
    millisAtStart = millis();
    testName = Catch::getResultCapture().getCurrentTestName();
    waitHook = std::make_unique<WaitHook>(
            [this](bool)
            {
                countWait();
                return step();
            });
}

void I2cBusModel::stop()
{
    waitHook.reset();
    running = false;
}

bool I2cBusModel::waitIdle()
{
    // The driver call has returned: only the model itself can still act
    while (!idle)
    {
        if (!step())
        {
            return false;
        }
    }
    return true;
}

std::vector<I2cModelRecord> I2cBusModel::records()
{
    return recorded;
}

std::vector<std::string> I2cBusModel::busActions()
{
    std::vector<std::string> actions;
    for (const auto& record: records())
    {
        if (record.forced)
        {
            actions.emplace_back("FORCE");
            continue;
        }
        if (record.status == I2C_MODEL_NO_STATE)
        {
            actions.emplace_back("S");
            continue;
        }

        std::string text = hexByte(record.status) + ":";
        std::string separator;
        if (record.datWritten)
        {
            text += datAction(record);
            separator = " ";
        }

        const bool sta = (record.control & CON_STA) != 0;
        const bool sto = (record.control & CON_STO) != 0;
        if (sto && sta)
        {
            text += separator + "P S";
        }
        else if (sto)
        {
            text += separator + "P";
        }
        else if (sta)
        {
            text += separator + "Sr";
        }
        else if ((record.status == STATUS_ADDRESS_READ_ACK) || (record.status == STATUS_DATA_RECEIVED_ACK))
        {
            text += separator + ackAction(record.control);
        }
        else if (!record.datWritten)
        {
            text += "REL";
        }
        actions.push_back(text);
    }
    return actions;
}

size_t I2cBusModel::stepsUsed()
{
    return nextStep;
}

bool I2cBusModel::overrun()
{
    return overrunSeen;
}

void I2cBusModel::setMillisPerState(const uint32_t ms)
{
    millisPerState = ms;
}

void I2cBusModel::setMillisPerStall(const uint32_t ms)
{
    millisPerStall = ms;
}

bool I2cBusModel::step()
{
    // Every action of the model records the driver's action it answers
    const size_t recordsBefore = recorded.size();
    switch (phase)
    {
        case Phase::Idle:
            handleStartRequest();
            break;

        case Phase::Active:
            handleStep();
            break;

        case Phase::Busy:
            handleForcedAccess();
            break;

        case Phase::Stalled:
            handleRestart();
            break;
    }
    return recorded.size() != recordsBefore;
}

void I2cBusModel::countWait()
{
    ++waits;
    // Unsigned difference: a test may start near the wrap of millis()
    const uint32_t elapsedMs = millis() - millisAtStart;
    if ((waits <= STEP_LIMIT_WAITS) && (elapsedMs <= STEP_LIMIT_MS))
    {
        return;
    }
    char message[512];
    snprintf(message, sizeof(message),
             "I2C model: step limit of %u waits or %u ms exceeded in test case \"%s\": %u waits, %u ms, scenario of "
             "%u steps, %u used, last status 0x%02X, overrun %d, millis() %u",
             static_cast<unsigned>(STEP_LIMIT_WAITS), static_cast<unsigned>(STEP_LIMIT_MS), testName.c_str(),
             static_cast<unsigned>(waits), static_cast<unsigned>(elapsedMs), static_cast<unsigned>(scenario.size()),
             static_cast<unsigned>(nextStep), static_cast<unsigned>(lastStatus), static_cast<int>(overrunSeen),
             static_cast<unsigned>(millis()));
    // Catch2 reports the exception as a failure of the running test case or section; the next one goes on
    throw std::runtime_error(message);
}

void I2cBusModel::handleStartRequest()
{
    // The driver clears flags in CONCLR first and then sets STA in CONSET
    const uint32_t conset = _LPC_I2C.CONSET;
    if (((conset & CONSET_MODEL_MARKER) != 0) || ((conset & CON_STA) == 0))
    {
        return;
    }
    const uint32_t conclr = _LPC_I2C.CONCLR;
    control = ((control & ~conclr) | (conset & CON_MASK)) & ~CON_SI;
    idle = false;
    addRecord({I2C_MODEL_NO_STATE, conset, conclr, false, 0, control, false});
    presentNext();
}

void I2cBusModel::handleStep()
{
    // The driver writes DAT and CONSET first and clears SI in CONCLR last
    const uint32_t conclr = _LPC_I2C.CONCLR;
    if ((conclr & CON_SI) == 0)
    {
        return;
    }
    const uint32_t conset = _LPC_I2C.CONSET;
    const uint32_t dat = _LPC_I2C.DAT;

    if ((lastStatus == STATUS_ARBITRATION_LOST) &&
        ((conset & (CONSET_MODEL_MARKER | CON_STA | CON_I2EN)) == (CON_STA | CON_I2EN)))
    {
        // The driver released the bus (CONSET 0, STA and AA cleared) and has already requested the next START
        // (retry) before the model saw the release; that request cleared the same bits with SI.
        control = (control & ~conclr) & ~CON_SI;
        addRecord({lastStatus, 0, conclr, false, 0, control, false});
        writeStat(I2C_MODEL_NO_STATE);
        phase = Phase::Idle;
        handleStartRequest();
        return;
    }

    I2cModelRecord record{lastStatus, 0, conclr, false, 0, 0, false};
    if ((conset & CONSET_MODEL_MARKER) == 0)
    {
        record.conset = conset;
    }
    if ((dat & DAT_DRIVER_MASK) == 0)
    {
        record.datWritten = true;
        record.dat = static_cast<uint8_t>(dat);
    }
    control = ((control | (record.conset & CON_MASK)) & ~conclr) & ~CON_SI;
    record.control = control;
    addRecord(record);

    // STOP sent (or, in state 0x00, internal recovery); the hardware clears STO (15.7.1, Table 242)
    const bool stopSent = (control & CON_STO) != 0;
    control &= ~CON_STO;
    const bool startRequested = (control & CON_STA) != 0;
    if (stopSent && !startRequested)
    {
        endTransfer();
        return;
    }
    if (!stopSent && !startRequested && (lastStatus == STATUS_ARBITRATION_LOST))
    {
        // Bus released, not addressed slave (Table 236/237 0x38). The driver does not wait for the model here,
        // so the model writes nothing the driver could be writing at the same time.
        writeStat(I2C_MODEL_NO_STATE);
        phase = Phase::Idle;
        idle = true;
        return;
    }
    presentNext();
}

void I2cBusModel::handleForcedAccess()
{
    const uint32_t conset = _LPC_I2C.CONSET;
    if (((conset & CONSET_MODEL_MARKER) != 0) || ((conset & CON_STO) == 0))
    {
        return;
    }
    // CONCLR still holds the value of the START request, the driver only sets STO here
    const uint32_t conclr = _LPC_I2C.CONCLR;
    control = (control | (conset & CON_MASK)) & ~CON_SI;
    addRecord({I2C_MODEL_NO_STATE, conset, conclr, false, 0, control, true});
    // No STOP on the bus, the controller acts as if a STOP was received and sends the START (Fig 59)
    control &= ~CON_STO;
    presentNext();
}

void I2cBusModel::presentNext()
{
    if (nextStep >= scenario.size())
    {
        overrunSeen = true;
        enterStall();
        return;
    }

    const I2cModelStep step = scenario[nextStep];
    ++nextStep;
    if (step.status == I2C_MODEL_STALL)
    {
        enterStall();
        return;
    }
    if (step.status == I2C_MODEL_BUS_BUSY)
    {
        phase = Phase::Busy;
        return;
    }

    if (millisPerState > 0)
    {
        // Before SI: the driver reads the new time together with the new state
        setMillis(millis() + millisPerState);
    }
    lastStatus = step.status;
    writeStat(step.status);
    _LPC_I2C.DAT = DAT_MODEL_MARKER | step.rxByte;
    _LPC_I2C.CONCLR = 0;
    control |= CON_SI;
    phase = Phase::Active;
    // SI last, the driver reads STAT and DAT after it sees SI
    _LPC_I2C.CONSET = control | CONSET_MODEL_MARKER;
}

void I2cBusModel::enterStall()
{
    phase = Phase::Stalled;
    idle = true;
    if (millisPerStall > 0)
    {
        // The driver waits for SI and reads only the time
        setMillis(millis() + millisPerStall);
    }
    // No SI: the driver keeps waiting. The marker tells a later START request of the driver (retry after the time
    // limit) apart from the CONSET value it wrote before the stall.
    _LPC_I2C.CONSET = (control & ~CON_SI) | CONSET_MODEL_MARKER;
}

void I2cBusModel::handleRestart()
{
    // After the time limit the driver resets the controller and may request a new START (I2EN and STA in CONSET)
    const uint32_t conset = _LPC_I2C.CONSET;
    if (((conset & CONSET_MODEL_MARKER) != 0) || ((conset & (CON_STA | CON_I2EN)) != (CON_STA | CON_I2EN)))
    {
        return;
    }
    phase = Phase::Idle;
    handleStartRequest();
}

void I2cBusModel::endTransfer()
{
    lastStatus = I2C_MODEL_NO_STATE;
    writeStat(I2C_MODEL_NO_STATE);
    _LPC_I2C.DAT = DAT_MODEL_MARKER;
    _LPC_I2C.CONCLR = 0;
    phase = Phase::Idle;
    idle = true;
    // STO cleared last, the driver waits for it
    _LPC_I2C.CONSET = control | CONSET_MODEL_MARKER;
}

void I2cBusModel::addRecord(const I2cModelRecord& record)
{
    recorded.push_back(record);
}
