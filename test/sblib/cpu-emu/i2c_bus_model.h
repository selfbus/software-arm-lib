/**
 * Host model of the LPC111x I2C-bus controller in master mode (UM10398 chapter 15), for the unit tests of the I2C
 * drivers
 *
 * The model plays the controller on the emulated register block _LPC_I2C. It takes one step in each wait of the
 * driver (wait_hook.h): it waits for the driver's action (START request: STA in CONSET; state handled: SI in CONCLR),
 * records the written CONSET, CONCLR and DAT values and presents the next status code of the scenario in STAT with SI
 * set. A scenario is a list of status codes (Table 236, 237, 242). The model does not check the sequence; the tests
 * compare the bus actions.
 *
 * CONSET and CONCLR are plain memory, so the model sees only the last written value: the driver writes CONCLR before
 * CONSET for a START, DAT and CONSET before CONCLR for a state. Values the model writes carry marker bits (CONSET bit
 * 31, DAT bits 31:16, reserved in Table 220 and 222).
 *
 * Step limit: more than STEP_LIMIT_WAITS waits or STEP_LIMIT_MS of simulated time from start() on throw a
 * std::runtime_error naming the test case, so a driver loop that the model cannot end fails the running case. A loop
 * without any wait ends by the time limit of the CTest test.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef SBLIB_TEST_CPU_EMU_I2C_BUS_MODEL_H_
#define SBLIB_TEST_CPU_EMU_I2C_BUS_MODEL_H_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "sblib/i2c_master.h"
#include "i2c_emu_registers.h"
#include "wait_hook.h"

/// One state change of the controller as presented to the driver
struct I2cModelStep
{
    uint8_t status; //!< status code in STAT (Table 236/237/242) or one of the pseudo codes below
    uint8_t rxByte; //!< byte in DAT for the receive states 0x50 and 0x58
};

/// Pseudo status: no further state change (a slave stretches SCL without end) until a new START request (a retry)
constexpr uint8_t I2C_MODEL_STALL = 0xFF;

/// Pseudo status: the bus is busy, no START until the driver forces the access (15.10.6.3, Fig 59: STO with STA)
constexpr uint8_t I2C_MODEL_BUS_BUSY = 0xFE;

/// Status code of the record of a START request (no state information, Table 242 0xF8)
constexpr uint8_t I2C_MODEL_NO_STATE = 0xF8;

/// One recorded driver action
struct I2cModelRecord
{
    uint8_t status;     //!< status code the driver answered, I2C_MODEL_NO_STATE for a START request
    uint32_t conset;    //!< value written to CONSET, 0 if not written
    uint32_t conclr;    //!< value in CONCLR
    bool datWritten;    //!< driver wrote DAT in this step
    uint8_t dat;        //!< value written to DAT
    uint32_t control;   //!< control bits I2EN, STA, STO, AA after the action (before the hardware clears STO)
    bool forced;        //!< STO with STA while the bus was busy (forced access, Fig 59)
};

/// Register level model of the I2C controller, see the file comment
class I2cBusModel
{
public:
    /// Waits from start() on after which the model throws; a driver call of the tests takes fewer than a thousand
    static constexpr uint32_t STEP_LIMIT_WAITS = 100000;

    /// Simulated time from start() on after which the model throws; the longest call of the tests takes about 500 ms
    static constexpr uint32_t STEP_LIMIT_MS = 10000;

    /// Reset the register block _LPC_I2C and the I2C bits of the emulated SYSCON and IOCON.
    static void resetRegisters();

    /// Set up the I2C master for a test: resetRegisters(), both lines high (pull-ups) with the pins as inputs, then
    /// init() of the I2C master with the given bit rate.
    static void initMaster(I2cMasterSpeed speed = I2cMasterSpeed::Standard100kHz);

    explicit I2cBusModel(std::vector<I2cModelStep> steps);
    ~I2cBusModel();

    I2cBusModel(const I2cBusModel&) = delete;
    I2cBusModel& operator=(const I2cBusModel&) = delete;

    /// Install the model in the waits; the register block has to be in the state left by the driver's init.
    void start();

    /// Remove the model from the waits.
    void stop();

    /// After the driver call: take the remaining steps. @return true if idle, false if waiting for the driver.
    bool waitIdle();

    /// @return Recorded driver actions.
    [[nodiscard]] std::vector<I2cModelRecord> records();

    /// @return Bus actions, one per record: "S" START request, "FORCE" forced access, and "<st>:ADDR xx",
    ///         "<st>:TX xx", "<st>:ACK", "<st>:NACK", "<st>:Sr", "<st>:P" (in 0x00 without STOP on the bus),
    ///         "<st>:P S", "<st>:REL" (bus released) with <st> the status code in hex.
    [[nodiscard]] std::vector<std::string> busActions();

    /// @return Number of scenario steps presented to the driver.
    [[nodiscard]] size_t stepsUsed();

    /// @return true if the driver acted after the last step.
    [[nodiscard]] bool overrun();

    /// Advance millis() by ms before each presented state (0, default: the model does not touch the time).
    void setMillisPerState(uint32_t ms);

    /// Advance millis() by ms when the model enters a stall (0, default: the model does not touch the time).
    void setMillisPerStall(uint32_t ms);

private:
    enum class Phase : uint8_t
    {
        Idle,    //!< wait for a START request
        Active,  //!< SI set, wait for the driver's step
        Busy,    //!< START delayed, wait for the forced access
        Stalled, //!< no further state change until a new START request
    };

    /// One step, in the waiting thread. @return true if the model acted.
    bool step();
    /// Count a wait of the driver, throw beyond the step limit (see the file comment).
    void countWait();
    void handleStartRequest();
    void handleStep();
    void handleForcedAccess();
    void presentNext();
    void enterStall();
    void handleRestart();
    void endTransfer();
    void addRecord(const I2cModelRecord& record);

    std::vector<I2cModelStep> scenario;
    size_t nextStep;
    Phase phase;
    uint8_t lastStatus;
    uint32_t control;
    bool overrunSeen;
    uint32_t millisPerState;
    uint32_t millisPerStall;
    std::vector<I2cModelRecord> recorded;
    bool running;
    bool idle;
    uint32_t waits;         //!< waits of the driver since start()
    uint32_t millisAtStart; //!< millis() at start()
    std::unique_ptr<WaitHook> waitHook;
    std::string testName;
};

#endif /* SBLIB_TEST_CPU_EMU_I2C_BUS_MODEL_H_ */
