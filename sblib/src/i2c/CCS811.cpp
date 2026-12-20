/***************************************************
 This is a library for the CCS811 digital TVOC/eCO2 Sensor by CCMOSS/AMS
 http://www.ccmoss.com/gas-sensors#CCS811

 Updated: July 13, 2017

 The sensor uses I2C protocol to communicate, and requires 2 pins - SDA and SCL
 Another GPIO is also required to assert the WAKE pin for communication. this
 pin is passed by an argument in the begin function.

 A breakout board is available: https://github.com/AKstudios/CCS811Class-Breakout

 The ADDR pin on the sensor can be connected to VCC to set the address as 0x5A.
 The ADDR pin on the sensor can be connected to GND to set the address as 0x5B.

 Written by Akram Ali from AKstudios (www.akstudios.com)
 GitHub: https://github.com/AKstudios/

 BSD license, all text above must be included in any redistribution

 Adapted to Selfbus Library by Oliver Stefan (2018)
 Adapted to I2C functions by Oliver Stefan (2021), now through sblib/i2c_master.h
 ****************************************************/

#include <sblib/i2c/CCS811.h>
#include "sblib/i2c_master.h"
#include <sblib/timer.h>
#include <sblib/digital_pin.h>

namespace
{
    // Time limit of each I2C access. The driver uses no clock stretching, it waits with delay() and
    // delayMicroseconds(). The CCS811 data sheet is not at hand: the default of the I2C master is an assumption.
    constexpr uint32_t I2C_TIMEOUT_MS = I2cMaster::DEFAULT_TIMEOUT_MS;

    // Values of the read functions if the I2C access failed. The data sheet is not at hand, the bits are those the
    // driver uses: STATUS bit 7 FW_MODE, bit 4 APP_VALID, bit 3 DATA_READY, bit 0 ERROR.
    // readStatus(): no bit set, so no caller sees a valid application, the firmware mode or new data (begin() ends
    // with false, the data ready test of the RTR sensor is false).
    constexpr uint8_t STATUS_I2C_ERROR = 0x00;
    // getBaseline(): 0, which the MultiSensorAktor takes as "no baseline" and does not write back with setBaseline()
    constexpr uint16_t BASELINE_I2C_ERROR = 0;
    // readErrorID(): all bits set, the value is not an ERROR_ID the driver produces (0 means no error)
    constexpr uint8_t ERROR_ID_I2C_ERROR = 0xFF;

    // BASELINE register: two bytes, the most significant first
    constexpr uint8_t BASELINE_MSB_INDEX = 0;
    constexpr uint8_t BASELINE_LSB_INDEX = 1;
    constexpr uint32_t BITS_IN_BYTE = 8;
} // namespace


bool CCS811Class::begin(const uint8_t I2C_ADDR, const int WAKE_PIN) {
    delay(70); // from datasheet - up to 70ms on the first Reset after new application download; up to 20ms delay after power on
    _I2C_ADDR = I2C_ADDR;
    _WAKE_PIN = WAKE_PIN;
    i2cMaster.initIfNeeded();
    pinMode(_WAKE_PIN, OUTPUT); // set WAKE pin as OUTPUT

    uint8_t hw_id = readHW_ID();
    if (hw_id != 0x81) // this is the expected hardware ID
    {
        return false;
    }

    uint8_t status = readStatus();
    uint8_t bit = (status & (1 << 4)) != 0; // black magic to read APP_VALID bit from STATUS register
    if (bit != 1)
    {
        readErrorID(status);
        return false;
    }
    delayMicroseconds(20); //take a little time for Wake recognizing (without this time it fails)
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin
    i2cMaster.writeWithRetry(_I2C_ADDR, &APP_START, sizeof(APP_START), I2C_TIMEOUT_MS);

    digitalWrite(_WAKE_PIN, true);

    status = readStatus();
    bit = (status & (1 << 7)) != 0; // black magic to read FW_MODE bit from STATUS register
    if (bit != 1)
    {
        readErrorID(status);
        return false;
    }
    delayMicroseconds(20); //take a little time for Wake recognizing (without this time it fails)
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin

    /* Figure 13 CCS811 datasheet:
     *
     * Measure Mode Register
     * Bit         | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
     * Description | - |Drive mode |Int|Thr| - | - |
     *
     * Drive Mode
     * 000: Mode 0 – Idle (Measurements are disabled in this mode)
     * 001: Mode 1 – Constant power mode, IAQ measurement every second
     * 010: Mode 2 – Pulse heating mode IAQ measurement every 10 seconds
     * 011: Mode 3 – Low power pulse heating mode IAQ measurement every 60 seconds
     * 100: Mode 4 – Constant power mode, sensor measurement every 250ms
     */
    constexpr uint8_t i2cData[2] = {MEAS_MODE, 0x20}; // Mode 2 – Pulse heating mode IAQ measurement every 10 seconds
    i2cMaster.writeWithRetry(_I2C_ADDR, i2cData, sizeof(i2cData), I2C_TIMEOUT_MS);
    digitalWrite(_WAKE_PIN, true);

    return true;
}

char CCS811Class::readStatus(void) const
{
    delayMicroseconds(20); // recommended 20us delay while performing back to back I2C operations
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin
    uint8_t status;        // = STATUS;
    if (i2cMaster.writeReadWithRetry(_I2C_ADDR, &STATUS, 1, &status, 1, I2C_TIMEOUT_MS) != I2cMasterResult::Ok)
    {
        status = STATUS_I2C_ERROR;
    }
    digitalWrite(_WAKE_PIN, true);
    return status;
}

char CCS811Class::readHW_ID(void) const
{
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin
    uint8_t hw_id;         // = HW_ID;
    if (i2cMaster.writeReadWithRetry(_I2C_ADDR, &HW_ID, 1, &hw_id, 1, I2C_TIMEOUT_MS) != I2cMasterResult::Ok)
    {
        hw_id = 0;
    }
    digitalWrite(_WAKE_PIN, true);
    return hw_id;
}

// get the Baseline from CSS811
// A two byte read/write register which contains an encoded
// version of the current baseline used in Algorithm Calculations.
// A previously stored value may be written back to this two byte
// register and the Algorithms will use the new value in its
// calculations (until it adjusts it as part of its internal Automatic
// Baseline Correction).
uint16_t CCS811Class::getBaseline(void) const
{
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin
    uint8_t buffer[2];
    // read BASELINE register
    const I2cMasterResult result = i2cMaster.writeReadWithRetry(_I2C_ADDR, &BASELINE_REG, 1, buffer, 2, I2C_TIMEOUT_MS);

    digitalWrite(_WAKE_PIN, true);

    if (result != I2cMasterResult::Ok)
    {
        return BASELINE_I2C_ERROR;
    }
    return static_cast<uint16_t>((buffer[BASELINE_MSB_INDEX] << BITS_IN_BYTE) + buffer[BASELINE_LSB_INDEX]);
}

// set the baseline from before reading to the CCS811
void CCS811Class::setBaseline(const uint16_t baseline) const
{
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin
    const uint8_t i2cData[] = {BASELINE_REG, (uint8_t)(baseline >> 8), (uint8_t)baseline};
    i2cMaster.writeWithRetry(_I2C_ADDR, i2cData, sizeof(i2cData), I2C_TIMEOUT_MS);
    digitalWrite(_WAKE_PIN, true); // set WAKE_PIN high - this puts sensor in sleep mode (~2uA) and all I2C communications are ignored
}

char CCS811Class::readErrorID(const char _status) const
{
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin
    uint8_t error_id;      // = ERROR_ID;
    if (i2cMaster.writeReadWithRetry(_I2C_ADDR, &ERROR_ID, 1, &error_id, 1, I2C_TIMEOUT_MS) != I2cMasterResult::Ok)
    {
        error_id = ERROR_ID_I2C_ERROR;
    }
    digitalWrite(_WAKE_PIN, true);
    uint8_t bit = (_status & 1) != 0; // black magic to read ERROR bit from STATUS register
    if (bit)
        return error_id;
    else
        return 0;
}

void CCS811Class::sleep() const
{
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin
    constexpr uint8_t i2cData[] = {MEAS_MODE, 0x00};
    i2cMaster.writeWithRetry(_I2C_ADDR, i2cData, sizeof(i2cData), I2C_TIMEOUT_MS);
    digitalWrite(_WAKE_PIN, true); // set WAKE_PIN high - this puts sensor in sleep mode (~2uA) and all I2C communications are ignored
}

// set the Mode of the CSS811
// Mode 0 – Idle (Measurements are disabled in this mode)
// Mode 1 – Constant power mode, IAQ measurement every second
// Mode 2 – Pulse heating mode IAQ measurement every 10 seconds
// Mode 3 – Low power pulse heating mode IAQ measurement every 60
void CCS811Class::setMode(const uint8_t modeNumber) const
{
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin
    const uint8_t i2cData[] = {MEAS_MODE, (uint8_t)(modeNumber << 4)};
    i2cMaster.writeWithRetry(_I2C_ADDR, i2cData, sizeof(i2cData), I2C_TIMEOUT_MS);
    digitalWrite(_WAKE_PIN, true); // set WAKE_PIN high - this puts sensor in sleep mode (~2uA) and all I2C communications are ignored
}

// get the CO2 and TVOC Data from CSS811
bool CCS811Class::getData(void) {
    delayMicroseconds(20); // recommended 20us delay while performing back to back I2C operations
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin
    uint8_t buffer[4];

    // reading ALG_RESULT_DATA clears DATA_READY bit in 0x00
    const I2cMasterResult result =
            i2cMaster.writeReadWithRetry(_I2C_ADDR, &ALG_RESULT_DATA, 1, buffer, 4, I2C_TIMEOUT_MS);
    digitalWrite(_WAKE_PIN, true);

    if (result != I2cMasterResult::Ok)
    {
        return false;
    }

    CO2 = ((uint8_t)buffer[0] << 8) + buffer[1];
    TVOC = ((uint8_t)buffer[2] << 8) + buffer[3];

    return true;
}

int CCS811Class::readTVOC(void) const
{
    return TVOC;
}

int CCS811Class::readCO2(void) const
{
    return CO2;
}

// compensate for temperature and relative humidity
void CCS811Class::compensate(const float t, const float rh) const
{
    _digitalWrite(_WAKE_PIN, false);
    delayMicroseconds(50); // recommended 50us delay after asserting WAKE pin
    int _temp = 0;
    if (t > 0)
        _temp = (int)t + 0.5f; // this will round off the floating point to the nearest integer value
    else if (t < 0)            // account for negative temperatures
        _temp = (int)t - 0.5f;
    _temp = _temp + 25;   // temperature high byte is stored as T+25°C in the sensor's memory so the value of byte is positive
    const int _rh = (int)rh + 0.5f; // this will round off the floating point to the nearest integer value

    uint8_t _ENV_DATA[5];

    _ENV_DATA[0] = ENV_DATA;
    _ENV_DATA[1] = _rh << 1; // shift the binary number to left by 1. This is stored as a 7-bit value
    _ENV_DATA[2] = 0;        // most significant fractional bit. Using 0 here - gives us accuracy of +/-1%. Current firmware (2016) only supports fractional increments of 0.5
    _ENV_DATA[3] = _temp << 1;
    _ENV_DATA[4] = 0;

    //i2c_CCS811->Write(_I2C_ADDR, _ENV_DATA, sizeof(_ENV_DATA));
    i2cMaster.writeWithRetry(_I2C_ADDR, _ENV_DATA, sizeof(_ENV_DATA), I2C_TIMEOUT_MS);

    digitalWrite(_WAKE_PIN, true);
}

void CCS811Class::_digitalWrite(const int WAKE_PIN, const bool VAL) // asserts WAKE pin with a small delay to ensure reliable communication - thanks to djdehaan for this fix
{
    digitalWrite(WAKE_PIN, VAL);
    delayMicroseconds(60);
}
