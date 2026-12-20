/*
 * Source: https://github.com/cybergibbons/DS2482_OneWire/blob/master/OneWire.cpp
 * "A OneWire library using the DS2482 I2C->1-Wire bridge. Released under GPL."
 *
 * Ported to selfbus by Oliver Stefan (2021)
 */

#ifndef SBLIB_ONEWIRE_DS2482_H_
#define SBLIB_ONEWIRE_DS2482_H_

#include <sblib/core.h>

/**
 * Chose between a table based CRC (flash expensive, fast),
 * or a computed CRC (smaller, slow)
 * @warning crc8 lookup table size is 256 bytes!
 */
#define ONEWIRE_CRC8_TABLE          1

#define DS2482_COMMAND_RESET        0xF0    // Device reset

#define DS2482_COMMAND_SRP          0xE1    // Set read pointer
#define DS2482_POINTER_STATUS       0xF0
#define DS2482_STATUS_BUSY          (1<<0)
#define DS2482_STATUS_PPD           (1<<1)
#define DS2482_STATUS_SD            (1<<2)
#define DS2482_STATUS_LL            (1<<3)
#define DS2482_STATUS_RST           (1<<4)
#define DS2482_STATUS_SBR           (1<<5)
#define DS2482_STATUS_TSB           (1<<6)
#define DS2482_STATUS_DIR           (1<<7)
#define DS2482_POINTER_DATA         0xE1
#define DS2482_POINTER_CONFIG       0xC3
#define DS2482_CONFIG_APU           (1<<0)
#define DS2482_CONFIG_SPU           (1<<2)
#define DS2482_CONFIG_1WS           (1<<3)

#define DS2482_COMMAND_WRITECONFIG  0xD2
#define DS2482_COMMAND_RESETWIRE    0xB4
#define DS2482_COMMAND_WRITEBYTE    0xA5
#define DS2482_COMMAND_READBYTE     0x96
#define DS2482_COMMAND_SINGLEBIT    0x87
#define DS2482_COMMAND_TRIPLET      0x78

#define WIRE_COMMAND_SKIP           0xCC
#define WIRE_COMMAND_SELECT         0x55
#define WIRE_COMMAND_SEARCH         0xF0

#define DS2482_ERROR_TIMEOUT        (1<<0)
#define DS2482_ERROR_SHORT          (1<<1)
#define DS2482_ERROR_CONFIG         (1<<2)
#define DS2482_ERROR_I2C            (1<<3)  // An I2C access failed, see I2cMasterResult

class OneWireDS2482
{
public:
    OneWireDS2482();
    explicit OneWireDS2482(uint8_t address);

    uint8_t getAddress() const;
    uint8_t getError() const;
    //uint8_t checkPresence();

    void deviceReset();
    void setReadPointer(uint8_t readPointer) const;
    uint8_t setReadPointerAndRead(uint8_t readPointer) const;
    uint8_t readStatus() const;
    uint8_t readData() const;
    uint8_t waitOnBusy();
    uint8_t readConfig() const;
    void writeConfig(uint8_t config);
    void setStrongPullup();
    void clearStrongPullup();
    void setActivePullup();
    void clearActivePullup();
    //uint8_t setChannel(uint8_t ch);
    uint8_t wireReset();
    void wireWriteByte(uint8_t data, uint8_t power = 0);
    void wireWriteCmdAndData(uint8_t command, uint8_t data, uint8_t power = 0);
    uint8_t wireReadByte();
    void wireWriteBit(uint8_t data, uint8_t power = 0);
    uint8_t wireReadBit();
    void wireSkip();
    void wireSelect(const uint8_t rom[8]);
    void wireResetSearch();
    uint8_t wireSearch(uint8_t* address);

    // emulation of original OneWire library
    void reset_search();
    uint8_t search(uint8_t* newAddr);
    static uint8_t crc8(const uint8_t* addr, uint8_t len);
    uint8_t reset(void);
    void select(const uint8_t rom[8]);
    void skip(void);
    void write(uint8_t v, uint8_t power = 0);
    uint8_t read(void);
    uint8_t read_bit(void);
    void write_bit(uint8_t v);

private:
    //void begin();
    //uint8_t end();
    void writeByte(uint8_t) const;
    void writeBytes(const uint8_t* data, uint8_t data_length) const;
    bool readRegister(uint8_t readPointer, uint8_t& value) const;

    bool activePullUpEnabled = false;
    uint8_t mAddress = 0x18; //!< Address is determined by two pins on the DS2482 AD1/AD0
    mutable uint8_t mError = 0; //!< DS2482_ERROR_* bits, also set by the const read and write functions

    uint8_t searchAddress[8]{};
    uint8_t searchLastDiscrepancy = 0;
    uint8_t searchLastDeviceFlag = 0;
};

#endif /* SBLIB_ONEWIRE_DS2482_H_ */
