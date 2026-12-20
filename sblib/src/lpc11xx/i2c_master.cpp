/**
 * I2C-bus master, transport of the LPC111x I2C-bus controller, see i2c_master.h. The parameter checks and the error
 * handling of the ...WithRetry() functions are in ../i2c_master.cpp and in I2cMaster::parametersValid().
 *
 * LPC111x source: NXP user manual UM10398 (Rev. 12.4, 22 December 2016), chapter 15. Each master state handled below
 * names its status code and table:
 *   0x08 START sent                   Table 236/237   address with direction bit into DAT, clear STA
 *   0x10 repeated START sent          Table 236/237   as 0x08, direction read after the bytes to send
 *   0x18 SLA+W sent, ACK              Table 236       load the next byte, or repeated START, or STOP
 *   0x20 SLA+W sent, NOT ACK          Table 236       STOP -> AddressNak
 *   0x28 data sent, ACK               Table 236       as 0x18
 *   0x30 data sent, NOT ACK           Table 236       STOP -> DataNak
 *   0x38 arbitration lost             Table 236/237   STA = 0, STO = 0: bus released -> ArbitrationLost
 *   0x40 SLA+R sent, ACK              Table 237       AA = 1 if more than one byte follows, else AA = 0
 *   0x48 SLA+R sent, NOT ACK          Table 237       STOP -> AddressNak
 *   0x50 data received, ACK sent      Table 237       read DAT; AA = 0 before the last byte
 *   0x58 data received, NOT ACK sent  Table 237       read DAT, STOP -> Ok
 *   0x00 bus error                    Table 242       STO = 1 and SI = 0: no STOP on the bus, not addressed slave
 * Slave states cannot occur, AA stays 0 outside the master receiver states (15.8.1, Table 232). A state that is
 * not in the list resets the controller (BusError).
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "sblib/i2c_master.h"
#include "sblib/platform.h"
#include "sblib/timer.h"

namespace
{
    // Control bits, CONSET Table 220 and CONCLR Table 227. CONCLR bit 4 is reserved: STO is cleared by the hardware.
    constexpr uint32_t CON_AA = 1u << 2;
    constexpr uint32_t CON_SI = 1u << 3;
    constexpr uint32_t CON_STO = 1u << 4;
    constexpr uint32_t CON_STA = 1u << 5;
    constexpr uint32_t CON_I2EN = 1u << 6;

    // STAT bits 7:3 hold the status code, Table 221
    constexpr uint32_t STATUS_CODE_Pos = 3;
    constexpr uint32_t STATUS_CODE_Msk = 0x1Fu << STATUS_CODE_Pos;

    // Status codes of the master modes
    constexpr uint32_t STATUS_BUS_ERROR = 0x00;           // Table 242
    constexpr uint32_t STATUS_START_SENT = 0x08;          // Table 236/237
    constexpr uint32_t STATUS_REPEATED_START_SENT = 0x10; // Table 236/237
    constexpr uint32_t STATUS_ADDRESS_WRITE_ACK = 0x18;   // Table 236
    constexpr uint32_t STATUS_ADDRESS_WRITE_NAK = 0x20;   // Table 236
    constexpr uint32_t STATUS_DATA_SENT_ACK = 0x28;       // Table 236
    constexpr uint32_t STATUS_DATA_SENT_NAK = 0x30;       // Table 236
    constexpr uint32_t STATUS_ARBITRATION_LOST = 0x38;    // Table 236/237
    constexpr uint32_t STATUS_ADDRESS_READ_ACK = 0x40;    // Table 237
    constexpr uint32_t STATUS_ADDRESS_READ_NAK = 0x48;    // Table 237
    constexpr uint32_t STATUS_DATA_RECEIVED_ACK = 0x50;   // Table 237
    constexpr uint32_t STATUS_DATA_RECEIVED_NAK = 0x58;   // Table 237

    // Direction bit after the 7-bit address, 15.8.1/15.8.2
    constexpr uint8_t ADDRESS_READ_BIT = 0x01;

    // Pins (15.6, Table 218): IOCON_PIO0_4 = SCL, IOCON_PIO0_5 = SDA, chapter 8, Table 116 and Table 117
    constexpr uint32_t IOCON_FUNC_Pos = 0;
    constexpr uint32_t IOCON_FUNC_Msk = 0x7u << IOCON_FUNC_Pos;
    constexpr uint32_t IOCON_FUNC_GPIO = 0x0;
    constexpr uint32_t IOCON_FUNC_I2C = 0x1;
    constexpr uint32_t IOCON_I2C_MODE_Pos = 8;
    constexpr uint32_t IOCON_I2C_MODE_Msk = 0x3u << IOCON_I2C_MODE_Pos; // I2CMODE 00: Standard-mode/Fast-mode I2C

    // PIO0_4 and PIO0_5 in the GPIO port 0 registers, chapter 12, Table 173
    constexpr uint32_t PIN_SCL_Pos = 4;
    constexpr uint32_t PIN_SCL_Msk = 1u << PIN_SCL_Pos;
    constexpr uint32_t PIN_SDA_Pos = 5;
    constexpr uint32_t PIN_SDA_Msk = 1u << PIN_SDA_Pos;

    // Clock and reset of the block (15.2): SYSAHBCLKCTRL bit 5, Table 21; PRESETCTRL I2C_RST_N bit 1, Table 9
    constexpr uint32_t SYS_AHB_CLK_CTRL_I2C = 1u << 5;
    constexpr uint32_t PRESET_CTRL_I2C_RST_N = 1u << 1;

    // SCLH and SCLL, 15.7.5.1: each at least 4
    constexpr uint32_t SCL_COUNT_MIN = 4;

    /**
     * @brief One transfer: bytes to send, then bytes to receive after a repeated START.
     */
    struct Transfer
    {
        uint8_t address;
        const uint8_t* txData;
        uint32_t txLength;
        uint32_t txDone;
        uint8_t* rxData;
        uint32_t rxLength;
        uint32_t rxDone;
        bool receiving;
    };

    bool timeUp(const uint32_t start, const uint32_t limitMs)
    {
        return elapsed(start) > limitMs;
    }

    void setPinFunction(const uint32_t function)
    {
        LPC_IOCON->PIO0_4 = (LPC_IOCON->PIO0_4 & ~(IOCON_FUNC_Msk | IOCON_I2C_MODE_Msk)) | function;
        LPC_IOCON->PIO0_5 = (LPC_IOCON->PIO0_5 & ~(IOCON_FUNC_Msk | IOCON_I2C_MODE_Msk)) | function;
    }

    /**
     * @brief Bring the controller into the idle master state: all flags off, I2EN cleared and set again.
     *        With I2EN = 0 the block is in the "not addressed" slave state and STO is forced to 0 (15.7.1).
     */
    void resetController()
    {
        LPC_I2C->CONCLR = CON_AA | CON_SI | CON_STA | CON_I2EN;
        LPC_I2C->CONSET = CON_I2EN;
    }

    /**
     * @brief Finish the handling of a state: set the requested control bits, clear the others, clear SI last.
     *        CONSET is always written; writing 0 has no effect (Table 220).
     */
    void continueWith(const uint32_t setBits, const uint32_t clearBits)
    {
        LPC_I2C->CONSET = setBits;
        LPC_I2C->CONCLR = clearBits | CON_SI;
    }

    bool waitForStateChange(const uint32_t start, const uint32_t limitMs)
    {
        while ((LPC_I2C->CONSET & CON_SI) == 0)
        {
            if (timeUp(start, limitMs))
            {
                return false;
            }
        }
        return true;
    }

    /**
     * @brief Request a STOP and wait until the hardware has cleared STO (15.7.1).
     */
    I2cMasterResult stopWith(const I2cMasterResult result, const uint32_t start, const uint32_t limitMs)
    {
        continueWith(CON_STO, CON_STA | CON_AA);
        while ((LPC_I2C->CONSET & CON_STO) != 0)
        {
            if (timeUp(start, limitMs))
            {
                resetController();
                return I2cMasterResult::Timeout;
            }
        }
        return result;
    }

    uint8_t addressByte(const Transfer& transfer)
    {
        uint8_t value = static_cast<uint8_t>(transfer.address << 1);
        if (transfer.receiving)
        {
            value |= ADDRESS_READ_BIT;
        }
        return value;
    }

    /**
     * @brief Set AA for the next received byte: acknowledge it, or not if it is the last one (Table 237).
     */
    void acknowledgeNext(const Transfer& transfer)
    {
        if ((transfer.rxDone + 1) < transfer.rxLength)
        {
            continueWith(CON_AA, 0);
        }
        else
        {
            continueWith(0, CON_AA);
        }
    }

    void storeReceived(Transfer& transfer)
    {
        const uint8_t value = static_cast<uint8_t>(LPC_I2C->DAT);
        if (transfer.rxDone < transfer.rxLength)
        {
            transfer.rxData[transfer.rxDone] = value;
            ++transfer.rxDone;
        }
    }

    /**
     * @brief Wait for the START. Without it within half the time limit: forced access (15.10.6.3, Fig 59). STO with
     *        STA still set sends no STOP; the controller acts as if a STOP was received and transmits the START.
     * @return false if the START did not follow within the whole time limit
     */
    bool waitForStart(const uint32_t start, const uint32_t timeoutMs)
    {
        if (waitForStateChange(start, timeoutMs / 2))
        {
            return true;
        }
        LPC_I2C->CONSET = CON_STO;
        return waitForStateChange(start, timeoutMs);
    }

    /**
     * @brief SLA+W or data sent, ACK (Table 236): load the next byte, or a repeated START for the bytes to receive.
     * @return false if nothing is left to send or to receive; the caller then sends the STOP
     */
    bool sendNext(Transfer& transfer)
    {
        if (transfer.txDone < transfer.txLength)
        {
            LPC_I2C->DAT = transfer.txData[transfer.txDone];
            ++transfer.txDone;
            continueWith(0, 0);
            return true;
        }
        if (transfer.rxLength == 0)
        {
            return false;
        }
        transfer.receiving = true;
        continueWith(CON_STA, 0);
        return true;
    }

    /**
     * @brief Run the master state machine until the transfer ends.
     */
    I2cMasterResult runTransfer(Transfer& transfer, const uint32_t timeoutMs)
    {
        const uint32_t start = millis();

        // Master mode (15.8.1, Table 232): STA, SI and AA cleared, then STA set; the START follows when the bus is free
        LPC_I2C->CONCLR = CON_SI | CON_STA | CON_AA;
        LPC_I2C->CONSET = CON_I2EN | CON_STA;

        if (!waitForStart(start, timeoutMs))
        {
            resetController();
            return I2cMasterResult::Timeout;
        }

        while (true)
        {
            const uint32_t status = LPC_I2C->STAT & STATUS_CODE_Msk;
            switch (status)
            {
                case STATUS_START_SENT:
                case STATUS_REPEATED_START_SENT:
                    LPC_I2C->DAT = addressByte(transfer);
                    continueWith(0, CON_STA);
                    break;

                case STATUS_ADDRESS_WRITE_ACK:
                case STATUS_DATA_SENT_ACK:
                    if (!sendNext(transfer))
                    {
                        return stopWith(I2cMasterResult::Ok, start, timeoutMs);
                    }
                    break;

                case STATUS_ADDRESS_WRITE_NAK:
                case STATUS_ADDRESS_READ_NAK:
                    return stopWith(I2cMasterResult::AddressNak, start, timeoutMs);

                case STATUS_DATA_SENT_NAK:
                    return stopWith(I2cMasterResult::DataNak, start, timeoutMs);

                case STATUS_ARBITRATION_LOST:
                    continueWith(0, CON_STA | CON_AA);
                    return I2cMasterResult::ArbitrationLost;

                case STATUS_ADDRESS_READ_ACK:
                    acknowledgeNext(transfer);
                    break;

                case STATUS_DATA_RECEIVED_ACK:
                    storeReceived(transfer);
                    acknowledgeNext(transfer);
                    break;

                case STATUS_DATA_RECEIVED_NAK:
                    storeReceived(transfer);
                    return stopWith(I2cMasterResult::Ok, start, timeoutMs);

                case STATUS_BUS_ERROR:
                    return stopWith(I2cMasterResult::BusError, start, timeoutMs);

                default:
                    resetController();
                    return I2cMasterResult::BusError;
            }

            if (!waitForStateChange(start, timeoutMs))
            {
                resetController();
                return I2cMasterResult::Timeout;
            }
        }
    }

    bool waitPinHigh(const uint32_t pinMask, const uint32_t start, const uint32_t limitMs)
    {
        while ((LPC_GPIO0->DATA & pinMask) == 0)
        {
            if (timeUp(start, limitMs))
            {
                return false;
            }
        }
        return true;
    }

    /**
     * @brief Pull an open-drain line low (true) or release it (false), then wait half a clock period of the recovery.
     *
     * UM10398 12.3.1: a write of GPIOnDATA has no effect on the pin level while the pin is a GPIO input or has another
     * function, and a pin switched to output first drives the level it had. So the DIR bit is set first and the output
     * value 0 is written afterwards; clearing the DIR bit releases the line.
     */
    void pullLow(const uint32_t pinMask, const bool low)
    {
        if (low)
        {
            LPC_GPIO0->DIR |= pinMask;
            LPC_GPIO0->MASKED_ACCESS[pinMask] = 0;
        }
        else
        {
            LPC_GPIO0->DIR &= ~pinMask;
        }
        delayMicroseconds(I2cMaster::RECOVERY_HALF_PERIOD_US);
    }

    /**
     * @brief Clock pulses on SCL until the slave releases SDA, at most RECOVERY_PULSES_MAX (15.10.6.4).
     * @return Ok with SDA high, BusError with SDA still low after the last pulse, Timeout if SCL stays low: a device
     *         that holds SCL low cannot be resolved by the master.
     */
    I2cMasterResult clockUntilSdaHigh(const uint32_t start, const uint32_t limitMs)
    {
        for (uint32_t pulses = 0; (LPC_GPIO0->DATA & PIN_SDA_Msk) == 0; ++pulses)
        {
            if (pulses >= I2cMaster::RECOVERY_PULSES_MAX)
            {
                return I2cMasterResult::BusError;
            }
            if (!waitPinHigh(PIN_SCL_Msk, start, limitMs))
            {
                return I2cMasterResult::Timeout;
            }
            pullLow(PIN_SCL_Msk, true);
            pullLow(PIN_SCL_Msk, false);
        }
        return I2cMasterResult::Ok;
    }

    /**
     * @brief STOP on the GPIO lines: SDA low while SCL is low, SCL released, then SDA released while SCL is high.
     * @return Ok only with SDA high after the STOP: a slave that took the clock of the STOP as one more bit can hold it
     *         (BusError). Timeout if SCL stays low.
     */
    I2cMasterResult sendRecoveryStop(const uint32_t start, const uint32_t limitMs)
    {
        if (!waitPinHigh(PIN_SCL_Msk, start, limitMs))
        {
            return I2cMasterResult::Timeout;
        }
        pullLow(PIN_SCL_Msk, true);
        pullLow(PIN_SDA_Msk, true);
        LPC_GPIO0->DIR &= ~PIN_SCL_Msk;
        const bool sclReleased = waitPinHigh(PIN_SCL_Msk, start, limitMs);
        delayMicroseconds(I2cMaster::RECOVERY_HALF_PERIOD_US);
        pullLow(PIN_SDA_Msk, false);
        if (!sclReleased)
        {
            return I2cMasterResult::Timeout;
        }
        if ((LPC_GPIO0->DATA & PIN_SDA_Msk) == 0)
        {
            return I2cMasterResult::BusError;
        }
        return I2cMasterResult::Ok;
    }
} // namespace

void I2cMaster::init(const I2cMasterSpeed speed)
{
    setPinFunction(IOCON_FUNC_I2C);
    LPC_SYSCON->SYSAHBCLKCTRL |= SYS_AHB_CLK_CTRL_I2C;
    LPC_SYSCON->PRESETCTRL |= PRESET_CTRL_I2C_RST_N;

    // 15.7.5.1, equation 4 and Table 226: SCLH + SCLL = I2C_PCLK / bit rate. Fast-mode gets a longer LOW than HIGH
    // period, as 15.7.5 notes for the I2C-bus specification.
    const uint32_t clocksPerBit = SystemCoreClock / static_cast<uint32_t>(speed);
    uint32_t high = clocksPerBit / 2;
    if (speed == I2cMasterSpeed::Fast400kHz)
    {
        high = clocksPerBit / 3;
    }
    if (high < SCL_COUNT_MIN)
    {
        high = SCL_COUNT_MIN;
    }
    uint32_t low = SCL_COUNT_MIN;
    if (clocksPerBit > (high + SCL_COUNT_MIN))
    {
        low = clocksPerBit - high;
    }
    LPC_I2C->SCLH = high;
    LPC_I2C->SCLL = low;

    resetController();
    initialized = true;
}

I2cMasterResult I2cMaster::transfer(const uint8_t address, const uint8_t* txData, const uint32_t txLength,
                                    uint8_t* rxData, const uint32_t rxLength, const uint32_t timeoutMs)
{
    if (!parametersValid(timeoutMs, address))
    {
        return I2cMasterResult::InvalidParameter;
    }
    Transfer job{address, txData, txLength, 0, rxData, rxLength, 0, txLength == 0};
    return runTransfer(job, timeoutMs);
}

// Bus recovery. Sources: UM10398 15.10.6.4 with Fig 60 (software forces up to 9 clock pulses on SCL until the slave
// releases SDA; SCL held low can only be resolved by the device that holds it), UM10204 Rev. 7.0 3.1.16 "Bus clear"
// (nine clock pulses). Then a STOP releases the bus (UM10204 3.1.4; driver decision, i2c_master.h); SDA still low
// after nine pulses is left to the caller as BusError. The START of the next transfer synchronizes the slaves
// (15.10.6.4). At the end the pins return to I2C first and then the controller is reset; I2EN is already cleared at
// the beginning.
I2cMasterResult I2cMaster::recoverBus(const uint32_t timeoutMs)
{
    if (!parametersValid(timeoutMs))
    {
        return I2cMasterResult::InvalidParameter;
    }
    const uint32_t start = millis();

    // Controller off, pins as GPIO (open-drain) with both lines released (direction input). No output value here: it
    // would have no effect (12.3.1), pullLow() writes it after the switch to output.
    LPC_I2C->CONCLR = CON_AA | CON_SI | CON_STA | CON_I2EN;
    LPC_GPIO0->DIR &= ~(PIN_SCL_Msk | PIN_SDA_Msk);
    setPinFunction(IOCON_FUNC_GPIO);

    I2cMasterResult result = clockUntilSdaHigh(start, timeoutMs);
    if (result == I2cMasterResult::Ok)
    {
        result = sendRecoveryStop(start, timeoutMs);
    }

    // The pins are cleaned up here only, for every result
    setPinFunction(IOCON_FUNC_I2C);
    resetController();
    return result;
}
