/**
 * Behaviour cases of the I2C master (sblib/inc/sblib/i2c_master.h)
 *
 * Each case names a call, what the slave and the bus do in each transfer attempt and in the recovery, and the expected
 * outcome: result, transfers started, recovery runs, clock pulses, STOP, repeated START. An adapter per host test
 * target turns a case into the scenario of its model and returns an Observed (LPC111x:
 * test/lib-test-cases/src/test_i2c_master.cpp).
 *
 * A case is written with named setters, for example Case("write two bytes").write(2).bus(Bus::Ack).expect(...).
 * Each expectation names its source:
 *  - UM10204  I2C-bus specification, Rev. 7.0: 3.1.4 START/STOP, 3.1.6 ACK/NACK, 3.1.8 arbitration, 3.1.9 clock
 *             stretching, 3.1.10 address and R/W bit (Figure 13 repeated START), 3.1.16 bus clear
 *  - UM10398  LPC111x user manual, Rev. 12.4, chapter 15: Table 236/237 master transmitter/receiver, Table 242 bus
 *             error, 15.10.6.3 forced access (Fig 59), 15.10.6.4 obstructed bus (Fig 60)
 *  - "driver decision, i2c_master.h" where no manual prescribes the behaviour.
 * A case that a model cannot show is marked as not mappable, with the reason.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef SBLIB_TEST_COMMON_I2C_MASTER_CASES_H_
#define SBLIB_TEST_COMMON_I2C_MASTER_CASES_H_

#include "sblib/i2c_master.h"
#include <array>
#include <catch.hpp>
#include <cstdint>

namespace i2c_master_cases
{
    /// 7-bit address of the slave in all cases
    constexpr uint8_t SLAVE_ADDRESS = 0x23;

    /// Bytes the master sends (the first txLength of them)
    constexpr uint8_t TX_BYTES[]{0x01, 0x10, 0x7E};

    /// Bytes the slave sends on a read (the first rxLength of them)
    constexpr uint8_t RX_BYTES[]{0xAB, 0xCD, 0x5A};

    /// SDA is never released by the slave
    constexpr uint32_t NEVER = UINT32_MAX;

    /// Most transfer attempts of a case: the first one and the one more attempt of the error handling, and one
    /// attempt more that must not happen
    constexpr uint32_t MAX_ATTEMPTS = 3;

    enum class Call : uint8_t
    {
        Write,
        Read,
        WriteRead,
        RecoverBus,
    };

    /// What the slave and the bus do in one transfer attempt
    enum class Bus : uint8_t
    {
        None,             //!< no further attempt is prepared
        Ack,              //!< address and every byte acknowledged, the slave sends RX_BYTES
        AddressNak,       //!< the first address (SLA+W, or SLA+R of read()) is not acknowledged
        ReadAddressNak,   //!< writeRead(): the bytes are acknowledged, the SLA+R after the repeated START is not
        DataNak,          //!< the byte nakAt of the bytes to send is not acknowledged
        SclStretched,     //!< after the first address the slave holds SCL low beyond the time limit
        SclStretchedRead, //!< writeRead(): after the SLA+R the slave holds SCL low beyond the time limit
        ArbitrationLost,  //!< another master wins the bus during the first address
        BusError,         //!< after the first address the bus is disturbed: the LPC111x controller sees an illegal
                          //!< START or STOP
        BusBusy,          //!< the bus is busy, no START is possible until the master forces it; then as Ack
    };

    /// STOP on the bus at the end of the call
    enum class Stop : uint8_t
    {
        No,
        Yes,
        Unchecked, //!< the model has no line level for it; the reason is in the source of the expectation
    };

    /// Expected outcome of a case: result and source, the rest by the setters (default: none of them)
    struct Expect
    {
        bool mapped = true;                           //!< false: the model cannot show the case, source holds why
        I2cMasterResult result = I2cMasterResult::Ok; //!< return value of the call
        uint32_t attempts = 0;                        //!< transfers started with a START (0: no bus access)
        uint32_t recoveries = 0;                      //!< recoverBus() runs of the error handling (not recoverBus())
        uint32_t pulses = 0;                          //!< SCL pulses of all recovery runs
        Stop stop = Stop::No;                         //!< STOP at the end of the call
        bool repeatedStart = false;                   //!< a repeated START was sent
        const char* source;                           //!< source of the expectation, or why the case cannot be shown

        constexpr Expect(const I2cMasterResult expectedResult, const char* sourceText)
            : result(expectedResult),
              source(sourceText)
        {}

        constexpr Expect transfers(const uint32_t count) const { return with(&Expect::attempts, count); }
        constexpr Expect recoveryRuns(const uint32_t count) const { return with(&Expect::recoveries, count); }
        constexpr Expect clockPulses(const uint32_t count) const { return with(&Expect::pulses, count); }
        constexpr Expect withStop() const { return with(&Expect::stop, Stop::Yes); }
        constexpr Expect withRepeatedStart() const { return with(&Expect::repeatedStart, true); }

        /// @return A copy with one field set, for the setters above.
        template<typename T>
        constexpr Expect with(T Expect::*field, const T value) const
        {
            Expect copy = *this;
            copy.*field = value;
            return copy;
        }
    };

    /// Case the model cannot show
    constexpr Expect notMappable(const char* reason)
    {
        Expect expectation(I2cMasterResult::Ok, reason);
        expectation.mapped = false;
        expectation.stop = Stop::Unchecked;
        return expectation;
    }

    /// One shared case, see the file comment; txLength/rxLength 0 without noTxBuffer()/noRxBuffer() pass a buffer
    struct Case
    {
        const char* name;
        Call call = Call::Write;
        bool withRetry = false;                            //!< writeWithRetry(), readWithRetry(), writeReadWithRetry()
        bool initialized = true;                           //!< init() called before
        uint8_t address = SLAVE_ADDRESS;
        uint32_t txLength = 0;
        uint32_t rxLength = 0;
        bool txNull = false;                               //!< nullptr instead of the bytes to send
        bool rxNull = false;                               //!< nullptr instead of the receive buffer
        uint32_t timeoutMs = I2cMaster::DEFAULT_TIMEOUT_MS;
        std::array<Bus, MAX_ATTEMPTS> attempts{};          //!< bus per transfer attempt, Bus::None after the last one
        uint32_t nakAt = 0;                                //!< Bus::DataNak: index of the byte that is not acknowledged
        uint32_t sdaReleasedAfter = 0;                     //!< the slave holds SDA low until this many recovery pulses
        bool sclHeld = false;                              //!< the slave holds SCL low during the recovery
        bool endsAtLimit = false;                          //!< a Timeout ends right at the time limit
        Expect expected{I2cMasterResult::Ok, ""};

        constexpr explicit Case(const char* caseName)
            : name(caseName)
        {}

        constexpr Case write(const uint32_t length) const
        {
            return with(&Case::call, Call::Write).with(&Case::txLength, length);
        }

        constexpr Case read(const uint32_t length) const
        {
            return with(&Case::call, Call::Read).with(&Case::rxLength, length);
        }

        constexpr Case writeRead(const uint32_t sendLength, const uint32_t receiveLength) const
        {
            return with(&Case::call, Call::WriteRead).with(&Case::txLength, sendLength)
                    .with(&Case::rxLength, receiveLength);
        }

        constexpr Case recoverBus() const { return with(&Case::call, Call::RecoverBus); }
        constexpr Case retry() const { return with(&Case::withRetry, true); }
        constexpr Case notInitialized() const { return with(&Case::initialized, false); }
        constexpr Case to(const uint8_t slaveAddress) const { return with(&Case::address, slaveAddress); }
        constexpr Case noTxBuffer() const { return with(&Case::txNull, true); }
        constexpr Case noRxBuffer() const { return with(&Case::rxNull, true); }
        constexpr Case limit(const uint32_t ms) const { return with(&Case::timeoutMs, ms); }
        constexpr Case nakOnByte(const uint32_t index) const { return with(&Case::nakAt, index); }
        /// The slave holds SDA low until this many recovery pulses (NEVER: held)
        constexpr Case sdaHeldFor(const uint32_t pulses) const { return with(&Case::sdaReleasedAfter, pulses); }
        constexpr Case sclHeldLow() const { return with(&Case::sclHeld, true); }
        constexpr Case timeoutAtLimit() const { return with(&Case::endsAtLimit, true); }
        constexpr Case expect(const Expect& expectation) const { return with(&Case::expected, expectation); }


        /// Bus of the first, second and third transfer attempt
        constexpr Case bus(const Bus first, const Bus second = Bus::None, const Bus third = Bus::None) const
        {
            return with(&Case::attempts, std::array<Bus, MAX_ATTEMPTS>{first, second, third});
        }

        /// @return Bus of the first transfer attempt
        constexpr Bus firstAttempt() const { return attempts.front(); }

        /// @return A copy with one field set, for the setters above.
        template<typename T>
        constexpr Case with(T Case::*field, const T value) const
        {
            Case copy = *this;
            copy.*field = value;
            return copy;
        }

        /// @return Expectation for the LPC111x transport.
        constexpr const Expect& lpc() const
        {
            return expected;
        }

    };

    using Result = I2cMasterResult;
    constexpr uint32_t LIMIT = 20; //!< time limit of the cases with a stall, as in the tests of the LPC111x

    // Sources of the expectations, see the file comment
    constexpr const char* SRC_OK = "UM10204 3.1.10, Figure 9: transfer ends with a STOP; UM10398 Table 236 0x28, "
                                   "Table 237 0x58: STOP";
    constexpr const char* SRC_WRITE_READ = "UM10204 3.1.10, Figure 13: repeated START, SLA+R; UM10398 Table 236 0x28 "
                                           "STA, Table 237 0x10";
    constexpr const char* SRC_ADDRESS_NAK = "UM10204 3.1.6: NACK, STOP; UM10398 Table 236 0x20, Table 237 0x48: "
                                            "STOP";
    constexpr const char* SRC_DATA_NAK = "UM10204 3.1.6: NACK, STOP; UM10398 Table 236 0x30: STOP";
    constexpr const char* SRC_TIMEOUT = "UM10204 3.1.9: clock stretching without limit; Timeout at the limit, reset "
                                        "without STOP: driver decision, i2c_master.h";
    constexpr const char* SRC_ADDRESS_MAX = "UM10204 3.1.10: 7-bit address; reserved addresses (3.1.12) not checked: "
                                            "driver decision, i2c_master.h";
    constexpr const char* SRC_INVALID = "driver decision, i2c_master.h: InvalidParameter for address, buffer, length 0 "
                                        "and limit below MIN_TIMEOUT_MS";
    constexpr const char* SRC_NOT_INITIALIZED = "driver decision, i2c_master.h: InvalidParameter if not initialized";
    constexpr const char* SRC_RETRY = "driver decision, i2c_master.h: Timeout/BusError -> recoverBus() once, one more "
                                      "attempt";
    constexpr const char* SRC_RETRY_NAK = "driver decision, i2c_master.h: AddressNak/DataNak no further attempt";
    constexpr const char* SRC_RECOVERY = "UM10398 15.10.6.4, Fig 60; UM10204 3.1.16: up to nine pulses; then a STOP "
                                         "(UM10204 3.1.4): driver decision, i2c_master.h";
    constexpr const char* SRC_RECOVERY_NO_STOP =
            "UM10204 3.1.16: SDA low after nine pulses; SCL held: UM10398 15.10.6.4; "
            "no STOP, BusError/Timeout: driver decision, i2c_master.h";

    constexpr const char* SRC_ARBITRATION_LPC = "UM10204 3.1.8; UM10398 Table 236/237 0x38: bus released, no STOP -> "
                                                "ArbitrationLost";
    constexpr const char* SRC_ARBITRATION_RETRY_LPC =
            "driver decision, i2c_master.h: ArbitrationLost one more attempt, "
            "no recovery";
    constexpr const char* SRC_BUS_ERROR_LPC = "UM10398 Table 242 0x00, 15.10.6.5: STO set, SI cleared, no STOP on the "
                                              "bus -> BusError";
    constexpr const char* SRC_FORCED_LPC = "UM10398 15.10.6.3, Fig 59: forced access, then the transfer; after half "
                                           "the limit: driver decision, i2c_master.h";

    // Expectations of the invalid calls
    constexpr Expect INVALID{Result::InvalidParameter, SRC_INVALID};
    constexpr Expect NOT_INITIALIZED{Result::InvalidParameter, SRC_NOT_INITIALIZED};
    constexpr uint32_t BELOW_MIN = I2cMaster::MIN_TIMEOUT_MS - 1;     //!< the largest limit that is too small
    constexpr uint8_t ADDRESS_ABOVE_MAX = I2cMaster::ADDRESS_MAX + 1; //!< the smallest address that is too large
    constexpr uint32_t SCL_HELD_LIMIT = 5;                            //!< time limit of the recovery with SCL held

    /// The shared cases
    inline const Case CASES[]{
        // ---- successful transfers ----
        Case("write two bytes").write(2).bus(Bus::Ack).expect(Expect(Result::Ok, SRC_OK).transfers(1).withStop()),
        Case("read two bytes").read(2).bus(Bus::Ack).expect(Expect(Result::Ok, SRC_OK).transfers(1).withStop()),
        Case("read one byte").read(1).bus(Bus::Ack).expect(Expect(Result::Ok, SRC_OK).transfers(1).withStop()),
        Case("writeRead with repeated START").writeRead(1, 2).bus(Bus::Ack)
                .expect(Expect(Result::Ok, SRC_WRITE_READ).transfers(1).withStop().withRepeatedStart()),
        Case("write to the highest address").write(1).to(I2cMaster::ADDRESS_MAX).bus(Bus::Ack)
                .expect(Expect(Result::Ok, SRC_ADDRESS_MAX).transfers(1).withStop()),

        // ---- NOT ACK ----
        Case("write: address NAK").write(2).bus(Bus::AddressNak)
                .expect(Expect(Result::AddressNak, SRC_ADDRESS_NAK).transfers(1).withStop()),
        Case("read: address NAK").read(2).bus(Bus::AddressNak)
                .expect(Expect(Result::AddressNak, SRC_ADDRESS_NAK).transfers(1).withStop()),
        Case("writeRead: address NAK on SLA+W").writeRead(1, 2).bus(Bus::AddressNak)
                .expect(Expect(Result::AddressNak, SRC_ADDRESS_NAK).transfers(1).withStop()),
        Case("writeRead: address NAK on SLA+R").writeRead(1, 2).bus(Bus::ReadAddressNak)
                .expect(Expect(Result::AddressNak, SRC_ADDRESS_NAK).transfers(1).withStop().withRepeatedStart()),
        Case("write: data NAK on the second byte").write(3).bus(Bus::DataNak).nakOnByte(1)
                .expect(Expect(Result::DataNak, SRC_DATA_NAK).transfers(1).withStop()),
        Case("write: data NAK on the first byte").write(3).bus(Bus::DataNak).nakOnByte(0)
                .expect(Expect(Result::DataNak, SRC_DATA_NAK).transfers(1).withStop()),
        Case("writeRead: data NAK, no read").writeRead(1, 2).bus(Bus::DataNak).nakOnByte(0)
                .expect(Expect(Result::DataNak, SRC_DATA_NAK).transfers(1).withStop()),

        // ---- time limit ----
        Case("write: SCL stretched beyond the limit").write(1).limit(LIMIT).bus(Bus::SclStretched).timeoutAtLimit()
                .expect(Expect(Result::Timeout, SRC_TIMEOUT).transfers(1)),
        Case("write: SCL stretched, smallest limit").write(1).limit(I2cMaster::MIN_TIMEOUT_MS).bus(Bus::SclStretched)
                .timeoutAtLimit().expect(Expect(Result::Timeout, SRC_TIMEOUT).transfers(1)),
        Case("read: SCL stretched beyond the limit").read(2).limit(LIMIT).bus(Bus::SclStretched).timeoutAtLimit()
                .expect(Expect(Result::Timeout, SRC_TIMEOUT).transfers(1)),
        Case("writeRead: SCL stretched in the read").writeRead(1, 2).limit(LIMIT).bus(Bus::SclStretchedRead)
                .timeoutAtLimit().expect(Expect(Result::Timeout, SRC_TIMEOUT).transfers(1).withRepeatedStart()),

        // ---- bus error, arbitration, busy bus ----
        Case("write: bus error").write(1).bus(Bus::BusError)
                .expect(Expect(Result::BusError, SRC_BUS_ERROR_LPC).transfers(1)),
        Case("write: arbitration lost").write(1).bus(Bus::ArbitrationLost)
                .expect(Expect(Result::ArbitrationLost, SRC_ARBITRATION_LPC).transfers(1)),
        Case("write: busy bus, forced access").write(1).limit(LIMIT).bus(Bus::BusBusy)
                .expect(Expect(Result::Ok, SRC_FORCED_LPC).transfers(1).withStop()),

        // ---- error handling of the ...WithRetry() functions without recovery ----
        Case("retry: Ok, one attempt").write(2).retry().bus(Bus::Ack, Bus::Ack)
                .expect(Expect(Result::Ok, SRC_RETRY).transfers(1).withStop()),
        Case("retry: arbitration lost, then Ok").write(1).retry().bus(Bus::ArbitrationLost, Bus::Ack, Bus::Ack)
                .expect(Expect(Result::Ok, SRC_ARBITRATION_RETRY_LPC).transfers(2).withStop()),
        Case("retry: arbitration lost twice, no third attempt").write(1).retry()
                .bus(Bus::ArbitrationLost, Bus::ArbitrationLost, Bus::Ack)
                .expect(Expect(Result::ArbitrationLost, SRC_ARBITRATION_RETRY_LPC).transfers(2)),
        Case("retry: address NAK, no further attempt").read(2).retry().bus(Bus::AddressNak, Bus::Ack, Bus::Ack)
                .expect(Expect(Result::AddressNak, SRC_RETRY_NAK).transfers(1).withStop()),
        Case("retry: writeRead address NAK on SLA+R, no further attempt").writeRead(1, 2).retry()
                .bus(Bus::ReadAddressNak, Bus::Ack, Bus::Ack)
                .expect(Expect(Result::AddressNak, SRC_RETRY_NAK).transfers(1).withStop().withRepeatedStart()),
        Case("retry: data NAK, no further attempt").write(3).retry().bus(Bus::DataNak, Bus::Ack, Bus::Ack)
                .nakOnByte(1).expect(Expect(Result::DataNak, SRC_RETRY_NAK).transfers(1).withStop()),

        // ---- invalid parameters ----
        Case("invalid: write address 0x80").write(1).to(ADDRESS_ABOVE_MAX).expect(INVALID),
        Case("invalid: read address 0x80").read(1).to(ADDRESS_ABOVE_MAX).expect(INVALID),
        Case("invalid: writeRead address 0x80").writeRead(1, 1).to(ADDRESS_ABOVE_MAX).expect(INVALID),
        Case("invalid: write no bytes").write(1).noTxBuffer().expect(INVALID),
        Case("invalid: write length 0").write(0).expect(INVALID),
        Case("invalid: read no buffer").read(1).noRxBuffer().expect(INVALID),
        Case("invalid: read length 0").read(0).expect(INVALID),
        Case("invalid: writeRead no bytes").writeRead(1, 1).noTxBuffer().expect(INVALID),
        Case("invalid: writeRead tx length 0").writeRead(0, 1).expect(INVALID),
        Case("invalid: writeRead no buffer").writeRead(1, 1).noRxBuffer().expect(INVALID),
        Case("invalid: writeRead rx length 0").writeRead(1, 0).expect(INVALID),
        Case("invalid: write limit 0").write(1).limit(0).expect(INVALID),
        Case("invalid: write limit below the smallest").write(1).limit(BELOW_MIN).expect(INVALID),
        Case("invalid: read limit below the smallest").read(1).limit(BELOW_MIN).expect(INVALID),
        Case("invalid: writeRead limit below the smallest").writeRead(1, 1).limit(BELOW_MIN).expect(INVALID),
        Case("invalid: recoverBus limit 0").recoverBus().limit(0).expect(INVALID),
        Case("invalid: recoverBus limit below the smallest").recoverBus().limit(BELOW_MIN).expect(INVALID),
        Case("invalid: writeWithRetry address 0x80").write(1).retry().to(ADDRESS_ABOVE_MAX).expect(INVALID),
        Case("invalid: writeWithRetry no bytes").write(1).retry().noTxBuffer().expect(INVALID),
        Case("invalid: readWithRetry length 0").read(0).retry().expect(INVALID),
        Case("invalid: writeReadWithRetry no buffer").writeRead(1, 1).retry().noRxBuffer().expect(INVALID),
        Case("invalid: writeWithRetry limit below the smallest").write(1).retry().limit(BELOW_MIN).expect(INVALID),
        Case("invalid: readWithRetry limit below the smallest").read(1).retry().limit(BELOW_MIN).expect(INVALID),
        Case("invalid: writeReadWithRetry limit below the smallest").writeRead(1, 1).retry().limit(BELOW_MIN)
                .expect(INVALID),

        // ---- not initialized ----
        Case("not initialized: write").write(1).notInitialized().expect(NOT_INITIALIZED),
        Case("not initialized: read").read(1).notInitialized().expect(NOT_INITIALIZED),
        Case("not initialized: writeRead").writeRead(1, 1).notInitialized().expect(NOT_INITIALIZED),
        Case("not initialized: recoverBus").recoverBus().notInitialized().expect(NOT_INITIALIZED),
        Case("not initialized: writeWithRetry").write(1).retry().notInitialized().expect(NOT_INITIALIZED),
        Case("not initialized: readWithRetry").read(1).retry().notInitialized().expect(NOT_INITIALIZED),
        Case("not initialized: writeReadWithRetry").writeRead(1, 1).retry().notInitialized().expect(NOT_INITIALIZED),

        // ---- bus recovery ----
        Case("recovery: SDA free").recoverBus().bus(Bus::None).expect(Expect(Result::Ok, SRC_RECOVERY).withStop()),
        Case("recovery: SDA released after 1 pulse").recoverBus().bus(Bus::None).sdaHeldFor(1)
                .expect(Expect(Result::Ok, SRC_RECOVERY).clockPulses(1).withStop()),
        Case("recovery: SDA released after 9 pulses").recoverBus().bus(Bus::None)
                .sdaHeldFor(I2cMaster::RECOVERY_PULSES_MAX)
                .expect(Expect(Result::Ok, SRC_RECOVERY).clockPulses(I2cMaster::RECOVERY_PULSES_MAX).withStop()),
        Case("recovery: SDA released after 10 pulses").recoverBus().bus(Bus::None)
                .sdaHeldFor(I2cMaster::RECOVERY_PULSES_MAX + 1)
                .expect(Expect(Result::BusError, SRC_RECOVERY_NO_STOP).clockPulses(I2cMaster::RECOVERY_PULSES_MAX)),
        Case("recovery: SDA never released").recoverBus().bus(Bus::None).sdaHeldFor(NEVER)
                .expect(Expect(Result::BusError, SRC_RECOVERY_NO_STOP).clockPulses(I2cMaster::RECOVERY_PULSES_MAX)),
        Case("recovery: SCL held").recoverBus().limit(SCL_HELD_LIMIT).bus(Bus::None).sdaHeldFor(NEVER).sclHeldLow()
                .timeoutAtLimit().expect(Expect(Result::Timeout, SRC_RECOVERY_NO_STOP)),

        // ---- error handling with recovery ----
        Case("retry: Timeout, recovery, then Ok").write(1).retry().limit(LIMIT)
                .bus(Bus::SclStretched, Bus::Ack, Bus::Ack).sdaHeldFor(1)
                .expect(Expect(Result::Ok, SRC_RETRY).transfers(2).recoveryRuns(1).clockPulses(1).withStop()),
        Case("retry: Timeout twice, no third attempt").read(2).retry().limit(LIMIT)
                .bus(Bus::SclStretched, Bus::SclStretched, Bus::Ack).sdaHeldFor(NEVER)
                .expect(Expect(Result::Timeout, SRC_RETRY).transfers(2).recoveryRuns(1)
                                .clockPulses(I2cMaster::RECOVERY_PULSES_MAX)),
        Case("retry: writeRead Timeout in the read, recovery, then Ok").writeRead(1, 2).retry().limit(LIMIT)
                .bus(Bus::SclStretchedRead, Bus::Ack, Bus::Ack).sdaHeldFor(2)
                .expect(Expect(Result::Ok, SRC_RETRY).transfers(2).recoveryRuns(1).clockPulses(2).withStop()
                                .withRepeatedStart()),
        Case("retry: bus error, recovery, then Ok").write(1).retry().bus(Bus::BusError, Bus::Ack, Bus::Ack)
                .sdaHeldFor(1)
                .expect(Expect(Result::Ok, SRC_RETRY).transfers(2).recoveryRuns(1).clockPulses(1).withStop()),
    };

    /// What an adapter observed in its model for one case
    struct Observed
    {
        I2cMasterResult result;
        uint32_t attempts;   //!< transfers started with a START
        uint32_t recoveries; //!< recoverBus() runs of the error handling
        uint32_t pulses;     //!< SCL pulses of all recovery runs
        bool stop;           //!< STOP at the end of the call
        bool repeatedStart;  //!< a repeated START was sent
        bool received;       //!< the buffer holds the first rxLength bytes of RX_BYTES
        bool endedAtLimit;   //!< the call ended at its time limit, in the time base of the MCU
        bool resetAtEnd;     //!< the controller was reset to idle after the last transfer of the call
    };

    /// Call the master as the case says
    inline I2cMasterResult callMaster(I2cMaster& master, const Case& testCase, uint8_t* rxBuffer)
    {
        const uint8_t* tx = TX_BYTES;
        if (testCase.txNull)
        {
            tx = nullptr;
        }
        uint8_t* rx = rxBuffer;
        if (testCase.rxNull)
        {
            rx = nullptr;
        }
        if ((testCase.call == Call::Write) && testCase.withRetry)
        {
            return master.writeWithRetry(testCase.address, tx, testCase.txLength, testCase.timeoutMs);
        }
        if (testCase.call == Call::Write)
        {
            return master.write(testCase.address, tx, testCase.txLength, testCase.timeoutMs);
        }
        if ((testCase.call == Call::Read) && testCase.withRetry)
        {
            return master.readWithRetry(testCase.address, rx, testCase.rxLength, testCase.timeoutMs);
        }
        if (testCase.call == Call::Read)
        {
            return master.read(testCase.address, rx, testCase.rxLength, testCase.timeoutMs);
        }
        if ((testCase.call == Call::WriteRead) && testCase.withRetry)
        {
            return master.writeReadWithRetry(testCase.address, tx, testCase.txLength, rx, testCase.rxLength,
                                             testCase.timeoutMs);
        }
        if (testCase.call == Call::WriteRead)
        {
            return master.writeRead(testCase.address, tx, testCase.txLength, rx, testCase.rxLength, testCase.timeoutMs);
        }
        return master.recoverBus(testCase.timeoutMs);
    }

    /// @return true if the buffer holds the first length bytes of RX_BYTES
    inline bool receivedAll(const uint8_t* buffer, const uint32_t length)
    {
        for (uint32_t i = 0; i < length; ++i)
        {
            if (buffer[i] != RX_BYTES[i])
            {
                return false;
            }
        }
        return true;
    }

    /// Compare the observation with the expectation of the MCU
    inline void requireExpected(const Case& testCase, const Expect& expectation, const Observed& observed)
    {
        INFO("case \"" << testCase.name << "\", source " << expectation.source);
        REQUIRE(expectation.mapped);
        REQUIRE(static_cast<int>(observed.result) == static_cast<int>(expectation.result));
        REQUIRE(observed.attempts == expectation.attempts);
        if (testCase.call != Call::RecoverBus)
        {
            REQUIRE(observed.recoveries == expectation.recoveries);
            // Driver decision, i2c_master.h: I2cMasterResult::Timeout resets the controller to idle. No other result
            // of a transfer ends with a reset.
            REQUIRE(observed.resetAtEnd == (expectation.result == I2cMasterResult::Timeout));
        }
        REQUIRE(observed.pulses == expectation.pulses);
        if (expectation.stop != Stop::Unchecked)
        {
            REQUIRE(observed.stop == (expectation.stop == Stop::Yes));
        }
        REQUIRE(observed.repeatedStart == expectation.repeatedStart);
        if ((expectation.result == I2cMasterResult::Ok) && (testCase.call != Call::RecoverBus) &&
            (testCase.rxLength > 0))
        {
            REQUIRE(observed.received);
        }
        if (testCase.endsAtLimit && (expectation.result == I2cMasterResult::Timeout))
        {
            REQUIRE(observed.endedAtLimit);
        }
    }
} // namespace i2c_master_cases

#endif /* SBLIB_TEST_COMMON_I2C_MASTER_CASES_H_ */
