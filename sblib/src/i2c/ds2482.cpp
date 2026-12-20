/*
 * Source: https://github.com/cybergibbons/DS2482_OneWire/blob/master/OneWire.cpp
 * "A OneWire library using the DS2482 I2C->1-Wire bridge. Released under GPL."
 *
 * Ported to selfbus by Oliver Stefan (2021)
 */

#include <sblib/i2c/ds2482.h>
#include "sblib/i2c_master.h"

namespace
{
    // Time limit of each I2C access. The driver uses no clock stretching, it polls the busy bit in the status
    // register between the accesses (waitOnBusy()). The DS2482 data sheet is not at hand: the default of the I2C
    // master is an assumption.
    constexpr uint32_t I2C_TIMEOUT_MS = I2cMaster::DEFAULT_TIMEOUT_MS;
    // Value of setReadPointerAndRead() (and so of readStatus(), readData() and readConfig()) if the I2C access failed.
    // 0xFF is chosen so that no caller reads a failure as a good value: as status it is busy with all flags set (the
    // loop in waitOnBusy() does not use it), as configuration it never equals a value written (the configuration
    // register reads back with the upper nibble 0), and as data byte it is what an idle 1-Wire bus reads, so a CRC
    // over such bytes fails. The error is reported by getError() with DS2482_ERROR_I2C; a caller that has to tell
    // a failure from a real 0xFF checks it there.
    // Read-modify-write: after a failed readConfig() the functions set/clear...Pullup() write a byte whose upper
    // nibble is not the complement of the lower one. What the DS2482 does with such a byte is not known, the data
    // sheet is not at hand.
    constexpr uint8_t I2C_ERROR_VALUE = 0xFF;
    // Value of waitOnBusy() if the I2C access failed: no flag set. The callers read presence (PPD), short (SD) and
    // the bit read (SBR) from it, so a failure is never taken as a presence pulse or a 1 bit, and wireSearch() ends
    // at its wireReset(). The 0xFF of the read functions would show PPD, SD and SBR as set.
    constexpr uint8_t I2C_ERROR_STATUS = 0x00;
} // namespace

//I2C *i2c_DS2842;


// Constructor with no parameters for compatability with OneWire lib
OneWireDS2482::OneWireDS2482() {
    i2cMaster.initIfNeeded();
}

OneWireDS2482::OneWireDS2482(const uint8_t address) {
    // Address is determined by two pins on the DS2482 AD1/AD0
    // Pass 0b00, 0b01, 0b10 or 0b11
    mAddress = 0x18 | address;
    i2cMaster.initIfNeeded();
}

uint8_t OneWireDS2482::getAddress() const
{
    return mAddress;
}

uint8_t OneWireDS2482::getError() const
{
    return mError;
}

// Helper functions to make dealing with I2C side easier
/*
void OneWireDS2482::begin() {
    i2c_DS2842->I2CStart();
}

uint8_t OneWireDS2482::end() {
    return i2c_DS2842->I2CStop();
}
*/
void OneWireDS2482::writeByte(const uint8_t data) const
{
    //i2c_DS2842->Write(mAddress, &data, 1); // 1 Byte
    if (i2cMaster.writeWithRetry(mAddress, &data, 1, I2C_TIMEOUT_MS) != I2cMasterResult::Ok)
    {
        mError |= DS2482_ERROR_I2C;
    }
}

void OneWireDS2482::writeBytes(const uint8_t *data, uint8_t data_length) const
{
    //i2c_DS2842->Write(mAddress, data, data_length);
    if (i2cMaster.writeWithRetry(mAddress, data, data_length, I2C_TIMEOUT_MS) != I2cMasterResult::Ok)
    {
        mError |= DS2482_ERROR_I2C;
    }
}

// Simply starts and ends an Wire transmission
// If no devices are present, this returns false
/*
uint8_t OneWireDS2482::checkPresence() {
    //begin();
    return !end() ? true : false;
}*/

// Performs a global reset of device state machine logic. Terminates any ongoing 1-Wire communication.
void OneWireDS2482::deviceReset() {
    //begin();
    write(DS2482_COMMAND_RESET);
    if (activePullUpEnabled) {
        setActivePullup();
    }
    //end();
}

// Sets the read pointer to the specified register. Overwrites the read pointer position of any 1-Wire communication command in progress.
void OneWireDS2482::setReadPointer(const uint8_t readPointer) const
{

    uint8_t data_buf[2];
    data_buf[0] = DS2482_COMMAND_SRP;
    data_buf[1] = readPointer;

    //begin();
    writeBytes(data_buf, 2);
    //end();
}

// Set the read pointer and read one byte. Returns false and sets DS2482_ERROR_I2C if the access failed; value is
// not set then.
bool OneWireDS2482::readRegister(const uint8_t readPointer, uint8_t& value) const
{
    uint8_t cmd[2];
    cmd[0] = DS2482_COMMAND_SRP;
    cmd[1] = readPointer;

    //begin();
    //i2c_DS2842->WriteRead(mAddress, data_buf, 2, 1, 0);
    const I2cMasterResult result = i2cMaster.writeReadWithRetry(mAddress, cmd, 2, &value, 1, I2C_TIMEOUT_MS);
    //end();
    if (result != I2cMasterResult::Ok)
    {
        mError |= DS2482_ERROR_I2C;
        return false;
    }
    return true;
}

// Returns the register content, after an I2C error I2C_ERROR_VALUE (and getError() has DS2482_ERROR_I2C)
uint8_t OneWireDS2482::setReadPointerAndRead(const uint8_t readPointer) const
{
    uint8_t data;
    if (!readRegister(readPointer, data))
    {
        return I2C_ERROR_VALUE;
    }
    return data;
}

// Read the status register
uint8_t OneWireDS2482::readStatus() const
{
    return setReadPointerAndRead(DS2482_POINTER_STATUS);
}

// Read the data register
uint8_t OneWireDS2482::readData() const
{
    return setReadPointerAndRead(DS2482_POINTER_DATA);
}

// Read the config register
uint8_t OneWireDS2482::readConfig() const
{
    return setReadPointerAndRead(DS2482_POINTER_CONFIG);
}

void OneWireDS2482::setStrongPullup() {
    writeConfig(readConfig() | DS2482_CONFIG_SPU);
}

void OneWireDS2482::clearStrongPullup() {
    writeConfig(readConfig() & ~DS2482_CONFIG_SPU);
}

void OneWireDS2482::setActivePullup() {
    activePullUpEnabled = true;
    writeConfig(readConfig() | DS2482_CONFIG_APU);
}

void OneWireDS2482::clearActivePullup() {
    activePullUpEnabled = false;
    writeConfig(readConfig() & ~DS2482_CONFIG_APU);
}

// Churn until the busy bit in the status register is clear.
// The first failed I2C access ends the loop at once: it returns I2C_ERROR_STATUS and getError() has DS2482_ERROR_I2C.
// A failed access takes at most 3 * (I2C_TIMEOUT_MS + 1) = 33 ms (access, bus recovery, access, see
// I2cMaster::writeReadWithRetry()). The recovery takes up to I2C_TIMEOUT_MS + 1 if a slave holds SCL, otherwise less
// than 1 ms. So the loop ends at the latest 33 ms after the failed access started, instead
// of repeating it up to 1000 times (about 30 s). If the device only stays busy, the loop is unchanged: 1000 reads.
uint8_t OneWireDS2482::waitOnBusy() {
    uint8_t status = DS2482_ERROR_TIMEOUT;

    for (int i = 1000; i > 0; i--) {
        if (!readRegister(DS2482_POINTER_STATUS, status))
        {
            return I2C_ERROR_STATUS;
        }
        if (!(status & DS2482_STATUS_BUSY))
            break;
        delayMicroseconds(20);
    }

    // if we have reached this point and we are still busy, there is an error
    if (status & DS2482_STATUS_BUSY)
        mError |= DS2482_ERROR_TIMEOUT;

    // Return the status so we don't need to explicitly do it again
    return status;
}

// Write to the config register
void OneWireDS2482::writeConfig(const uint8_t config) {
    wireWriteCmdAndData(DS2482_COMMAND_WRITECONFIG, config | (~config) << 4);

    // This should return the config bits without the complement
    if (readConfig() != config)
        mError |= DS2482_ERROR_CONFIG;
}

// Generates a 1-Wire reset/presence-detect cycle (Figure 4) at the 1-Wire line. The state
// of the 1-Wire line is sampled at tSI and tMSP and the result is reported to the host
// processor through the Status Register, bits PPD and SD.
uint8_t OneWireDS2482::wireReset() {
    waitOnBusy();
    // Datasheet warns that reset with SPU set can exceed max ratings
    clearStrongPullup();

    waitOnBusy();

    //begin();
    writeByte(DS2482_COMMAND_RESETWIRE);
    //end();

    const uint8_t status = waitOnBusy();

    if (status & DS2482_STATUS_SD) {
        mError |= DS2482_ERROR_SHORT;
    }

    return (status & DS2482_STATUS_PPD) ? true : false;
}

// Writes a single data byte to the 1-Wire line.
void OneWireDS2482::wireWriteByte(const uint8_t data, const uint8_t power) {
    uint8_t data_buf[2];
    data_buf[0] = DS2482_COMMAND_WRITEBYTE;
    data_buf[1] = data;

    waitOnBusy();
    if (power)
        setStrongPullup();


    //begin();
    writeBytes(data_buf, 2);
    //end();
}

// Writes a given Command and a single data Byte
void OneWireDS2482::wireWriteCmdAndData(const uint8_t command, const uint8_t data, const uint8_t power) {
    uint8_t data_buf[2];
    data_buf[0] = command;
    data_buf[1] = data;

    waitOnBusy();
    if (power)
        setStrongPullup();

    //begin();
    writeBytes(data_buf, 2);
    //end();
}

// Generates eight read-data time slots on the 1-Wire line and stores result in the Read Data Register.
uint8_t OneWireDS2482::wireReadByte() {
    waitOnBusy();
    //begin();
    writeByte(DS2482_COMMAND_READBYTE);
    //end();
    waitOnBusy();
    return readData();
}

// Generates a single 1-Wire time slot with a bit value “V” as specified by the bit byte at the 1-Wire line
// (see Table 2). A V value of 0b generates a write-zero time slot (Figure 5); a V value of 1b generates a
// write-one time slot, which also functions as a read-data time slot (Figure 6). In either case, the logic
// level at the 1-Wire line is tested at tMSR and SBR is updated.
void OneWireDS2482::wireWriteBit(const uint8_t data, const uint8_t power) {
    wireWriteCmdAndData(DS2482_COMMAND_SINGLEBIT, data ? 0x80 : 0x00, power);
}

// As wireWriteBit
uint8_t OneWireDS2482::wireReadBit() {
    wireWriteBit(1);
    const uint8_t status = waitOnBusy();
    return status & DS2482_STATUS_SBR ? 1 : 0;
}

// 1-Wire skip
void OneWireDS2482::wireSkip() {
    wireWriteByte(WIRE_COMMAND_SKIP);
}

void OneWireDS2482::wireSelect(const uint8_t rom[8]) {
    wireWriteByte(WIRE_COMMAND_SELECT);
    for (int i = 0; i < 8; i++)
        wireWriteByte(rom[i]);
}

//  1-Wire reset search algorithm
void OneWireDS2482::wireResetSearch() {
    searchLastDiscrepancy = 0;
    searchLastDeviceFlag = 0;

    for (int i = 0; i < 8; i++) {
        searchAddress[i] = 0;
    }
}

// Set the channel on the DS2482-800
/* Wir haben keinen DS2482...
 uint8_t OneWireDS2482::setChannel(uint8_t ch){
 uint8_t w[] = {0xf0, 0xe1, 0xd2, 0xc3, 0xb4, 0xa5, 0x96, 0x87};
 uint8_t r[] = {0xb8, 0xb1, 0xaa, 0xa3, 0x9c, 0x95, 0x8e, 0x87};
 waitOnBusy();
 begin();
 writeByte(0xc3);
 writeByte(w[ch]);
 end();
 waitOnBusy();
 return readByte() == r[ch];
 }
 */

// Perform a search of the 1-Wire bus
uint8_t OneWireDS2482::wireSearch(uint8_t *address) {
    uint8_t direction;
    uint8_t last_zero = 0;

    if (searchLastDeviceFlag)
        return 0;

    if (!wireReset())
        return 0;

    waitOnBusy();

    wireWriteByte(WIRE_COMMAND_SEARCH);

    for (uint8_t i = 0; i < 64; i++) {
        const int searchByte = i / 8;
        const int searchBit = 1 << i % 8;

        if (i < searchLastDiscrepancy)
            direction = searchAddress[searchByte] & searchBit;
        else
            direction = i == searchLastDiscrepancy;

        waitOnBusy();
        wireWriteCmdAndData(DS2482_COMMAND_TRIPLET, direction ? 0x80 : 0x00);

        const uint8_t status = waitOnBusy();

        const uint8_t id = status & DS2482_STATUS_SBR;
        const uint8_t comp_id = status & DS2482_STATUS_TSB;
        direction = status & DS2482_STATUS_DIR;

        if (id && comp_id) {
            return 0;
        } else {
            if (!id && !comp_id && !direction) {
                last_zero = i;
            }
        }

        if (direction)
            searchAddress[searchByte] |= searchBit;
        else
            searchAddress[searchByte] &= ~searchBit;
    }

    searchLastDiscrepancy = last_zero;

    if (!last_zero)
        searchLastDeviceFlag = 1;

    for (uint8_t i = 0; i < 8; i++)
        address[i] = searchAddress[i];

    return 1;
}

#if ONEWIRE_CRC8_TABLE
// This table comes from Dallas sample code where it is freely reusable,
// though Copyright (C) 2000 Dallas Semiconductor Corporation
static const uint8_t dscrc_table[] = { 0, 94, 188, 226, 97, 63, 221, 131, 194, 156, 126, 32, 163, 253, 31, 65, 157, 195,
        33, 127, 252, 162, 64, 30, 95, 1, 227, 189, 62, 96, 130, 220, 35, 125, 159, 193, 66, 28, 254, 160, 225, 191, 93,
        3, 128, 222, 60, 98, 190, 224, 2, 92, 223, 129, 99, 61, 124, 34, 192, 158, 29, 67, 161, 255, 70, 24, 250, 164,
        39, 121, 155, 197, 132, 218, 56, 102, 229, 187, 89, 7, 219, 133, 103, 57, 186, 228, 6, 88, 25, 71, 165, 251,
        120, 38, 196, 154, 101, 59, 217, 135, 4, 90, 184, 230, 167, 249, 27, 69, 198, 152, 122, 36, 248, 166, 68, 26,
        153, 199, 37, 123, 58, 100, 134, 216, 91, 5, 231, 185, 140, 210, 48, 110, 237, 179, 81, 15, 78, 16, 242, 172,
        47, 113, 147, 205, 17, 79, 173, 243, 112, 46, 204, 146, 211, 141, 111, 49, 178, 236, 14, 80, 175, 241, 19, 77,
        206, 144, 114, 44, 109, 51, 209, 143, 12, 82, 176, 238, 50, 108, 142, 208, 83, 13, 239, 177, 240, 174, 76, 18,
        145, 207, 45, 115, 202, 148, 118, 40, 171, 245, 23, 73, 8, 86, 180, 234, 105, 55, 213, 139, 87, 9, 235, 181, 54,
        104, 138, 212, 149, 203, 41, 119, 244, 170, 72, 22, 233, 183, 85, 11, 136, 214, 52, 106, 43, 117, 151, 201, 74,
        20, 246, 168, 116, 42, 200, 150, 21, 75, 169, 247, 182, 232, 10, 84, 215, 137, 107, 53 };

//
// Compute a Dallas Semiconductor 8 bit CRC. These show up in the ROM
// and the registers.  (note: this might better be done without to
// table, it would probably be smaller and certainly fast enough
// compared to all those delayMicrosecond() calls.  But I got
// confused, so I use this table from the examples.)
//
uint8_t OneWireDS2482::crc8(const uint8_t *addr, uint8_t len) {
    uint8_t crc = 0;

    while (len--) {
        crc = dscrc_table[crc ^ *addr++];
    }
    return crc;
}
#else
//
// Compute a Dallas Semiconductor 8 bit CRC directly.
// this is much slower, but much smaller, than the lookup table.
//
uint8_t OneWireDS2482::crc8(const uint8_t *addr, uint8_t len)
{
    uint8_t crc = 0;
    while (len--) {
        uint8_t inbyte = *addr++;
        for (uint8_t i = 8; i; i--) {
            uint8_t mix = (crc ^ inbyte) & 0x01;
            crc >>= 1;
            if (mix) crc ^= 0x8C;
            inbyte >>= 1;
        }
    }
    return crc;
}
#endif

// ****************************************
// These are here to mirror the functions in the original OneWire
// ****************************************

// This is a lazy way of getting compatibility with DallasTemperature
// Not all functions are implemented, only those used in DallasTemeperature
void OneWireDS2482::reset_search() {
    wireResetSearch();
}

uint8_t OneWireDS2482::search(uint8_t *newAddr) {
    return wireSearch(newAddr);
}

// Perform a 1-Wire reset cycle. Returns 1 if a device responds
// with a presence pulse.  Returns 0 if there is no device or the
// bus is shorted or otherwise held low for more than 250uS
uint8_t OneWireDS2482::reset(void) {
    return wireReset();
}

// Issue a 1-Wire rom select command, you do the reset first.
void OneWireDS2482::select(const uint8_t rom[8]) {
    wireSelect(rom);
}

// Issue a 1-Wire rom skip command, to address all on bus.
void OneWireDS2482::skip(void) {
    wireSkip();
}

// Write a byte.
// Ignore the power bit
void OneWireDS2482::write(const uint8_t v, const uint8_t power) {
    wireWriteByte(v, power);
}

// Read a byte.
uint8_t OneWireDS2482::read(void) {
    return wireReadByte();
}

// Read a bit.
uint8_t OneWireDS2482::read_bit(void) {
    return wireReadBit();
}

// Write a bit.
void OneWireDS2482::write_bit(const uint8_t v) {
    wireWriteBit(v);
}

// ****************************************
// End mirrored functions
// ****************************************
