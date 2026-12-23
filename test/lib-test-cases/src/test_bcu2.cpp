/*
 * Unit tests for class BCU2: individual address in the address table while the address table is loading
 *
 * Address tables from the KNX Standard v3.0.0, 03_05_01 Resources:
 * BCU 2 and masks 0701h/0705h 4.16.3.1 (1 octet length, individual address, group addresses),
 * SYSTEM B 4.16.8.2.4 Table 78 (2 octets length, group addresses only).
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include <sblib/eib/bcu2.h>
#include <sblib/eib/mask0701.h>
#include <sblib/eib/mask0705.h>
#include <sblib/eib/systemb.h>
#include <sblib/bits.h>
#include <sblib/utils.h>
#include <iap_emu.h>
#include <catch.hpp> // If possible, include catch.hpp as last header

namespace
{
    constexpr uint8_t ERASED_FLASH = 0xff;

    constexpr uint16_t OWN_ADDRESS = 0x1105;
    constexpr uint16_t GROUP_ADDRESS = 0x0801;

    // 4.16.3.1: the individual address follows the 1 octet length; the table starts at 0116h (4.16.3.2),
    // which is this offset from the start of the user EEPROM of BCU 2
    constexpr uint16_t BCU2_ADDR_TABLE_OFFSET = 0x16;
    constexpr int BCU2_OWN_ADDRESS_OCTET = 1;

    // Table 78: 2 octets length, then group address 1 (TSAP 1)
    constexpr uint16_t SYSTEMB_ADDR_TABLE_ADDRESS = 0x3a00;
    constexpr uint16_t SYSTEMB_ADDRESS_COUNT = 1;
    constexpr uint16_t SYSTEMB_ADDR_TABLE_LENGTH_SIZE = 2;
    constexpr uint16_t SYSTEMB_FIRST_GROUP_ADDRESS = SYSTEMB_ADDR_TABLE_ADDRESS + SYSTEMB_ADDR_TABLE_LENGTH_SIZE;
    constexpr int FIRST_TSAP = 1;

    constexpr int MANUFACTURER = 0x0004;
    constexpr int DEVICE_TYPE = 0x2060;
    constexpr int VERSION = 0x01;

    void writeWord(const BcuDefault& bcu, const uint16_t address, const uint16_t value)
    {
        *bcu.userMemoryPtr(address) = HIGH_BYTE(value);
        *bcu.userMemoryPtr(address + 1) = lowByte(value);
    }

    void setUpSystemBAddressTable(SYSTEMB& bcu)
    {
        bcu.userEeprom->addrTabAddr() = SYSTEMB_ADDR_TABLE_ADDRESS;
        writeWord(bcu, SYSTEMB_ADDR_TABLE_ADDRESS, SYSTEMB_ADDRESS_COUNT);
        writeWord(bcu, SYSTEMB_FIRST_GROUP_ADDRESS, GROUP_ADDRESS);
    }

    void checkSystemBAddressTable(SYSTEMB& bcu)
    {
        CHECK(bcu.addrTables->addrCount() == SYSTEMB_ADDRESS_COUNT);
        CHECK(bcu.addrTables->indexOfAddr(GROUP_ADDRESS) == FIRST_TSAP);
    }
} // namespace

TEMPLATE_TEST_CASE("BCU2 writes the individual address into the address table while loading", "[bcu2]", BCU2, MASK0701,
                   MASK0705)
{
    IAP_Init_Flash(ERASED_FLASH);
    TestType bcu;
    bcu.userEeprom->addrTabAddr() = bcu.userEeprom->startAddr() + BCU2_ADDR_TABLE_OFFSET;
    bcu.userEeprom->loadState()[OT_ADDR_TABLE] = LS_LOADING;

    bcu.setOwnAddress(OWN_ADDRESS);

    const uint8_t* addrTable = bcu.addrTables->addrTable();
    CHECK(makeWord(addrTable[BCU2_OWN_ADDRESS_OCTET], addrTable[BCU2_OWN_ADDRESS_OCTET + 1]) == OWN_ADDRESS);
    CHECK(bcu.ownAddress() == OWN_ADDRESS);
}

TEST_CASE("SYSTEMB keeps the individual address out of the address table while loading", "[bcu2]")
{
    IAP_Init_Flash(ERASED_FLASH);
    SYSTEMB bcu;
    setUpSystemBAddressTable(bcu);

    SECTION("setOwnAddress()")
    {
        bcu.userEeprom->loadState()[OT_ADDR_TABLE] = LS_LOADING;
        bcu.setOwnAddress(OWN_ADDRESS);
        checkSystemBAddressTable(bcu);
        CHECK(bcu.ownAddress() == OWN_ADDRESS);
    }

    SECTION("begin()")
    {
        bcu.setOwnAddress(OWN_ADDRESS);
        bcu.userEeprom->loadState()[OT_ADDR_TABLE] = LS_LOADING;
        bcu.begin(MANUFACTURER, DEVICE_TYPE, VERSION);
        checkSystemBAddressTable(bcu);
        CHECK(bcu.ownAddress() == OWN_ADDRESS);
    }
}
