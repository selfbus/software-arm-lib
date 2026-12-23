/*
 * Unit tests for class AddrTablesSYSTEMB
 *
 * Group address table of System B (mask 07B0h) from the KNX Standard v3.0.0, 03_05_01 Resources,
 * 4.16.8.2.4 (Table 78): 2 octets length, then the group addresses, no individual address.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include <sblib/eib/systemb.h>
#include <sblib/bits.h>
#include <sblib/utils.h>
#include <iap_emu.h>
#include <catch.hpp> // If possible, include catch.hpp as last header

namespace
{
    constexpr uint8_t ERASED_FLASH = 0xff;

    // Location of the group address table in the user EEPROM of System B (0x3300 to 0x3eff)
    constexpr uint16_t ADDR_TABLE_ADDRESS = 0x3a00;

    void setAddressCount(SYSTEMB& bcu, const uint16_t count)
    {
        *bcu.userMemoryPtr(ADDR_TABLE_ADDRESS) = HIGH_BYTE(count);
        *bcu.userMemoryPtr(ADDR_TABLE_ADDRESS + 1) = lowByte(count);
    }
} // namespace

TEST_CASE("AddrTablesSYSTEMB reads the number of group addresses with 2 octets", "[addr_tables_systemb]")
{
    IAP_Init_Flash(ERASED_FLASH);
    SYSTEMB bcu;
    bcu.userEeprom->addrTabAddr() = ADDR_TABLE_ADDRESS;

    SECTION("less than 256 group addresses")
    {
        constexpr uint16_t ADDRESS_COUNT = 3;
        setAddressCount(bcu, ADDRESS_COUNT);
        CHECK(bcu.addrTables->addrCount() == ADDRESS_COUNT);
    }

    SECTION("256 and more group addresses")
    {
        constexpr uint16_t ADDRESS_COUNT = 300;
        setAddressCount(bcu, ADDRESS_COUNT);
        CHECK(bcu.addrTables->addrCount() == ADDRESS_COUNT);
    }
}
