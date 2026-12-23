/*
 * Tests for the table address setters of the SYSTEM B user EEPROM (userEepromSYSTEMB.h)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "test_user_eeprom.h"

#include <cstdint>
#include <iap_emu.h>
#include <sblib/bits.h>
#include <sblib/eib/userEepromMASK0701.h>
#include <sblib/eib/userEepromSYSTEMB.h>
#include <vector>

#include <catch.hpp> // If possible, include catch.hpp as last header

namespace
{
    // The SYSTEM B user EEPROM keeps the table addresses at its own offsets, low byte first. The KNX standard doesn't
    // define this layout; the addresses are those the lib has written there through the getters so far.
    constexpr uint32_t ADDR_TAB_ADDR_LOW_ADDRESS = 0x3321;
    constexpr uint32_t ASSOC_TAB_ADDR_LOW_ADDRESS = 0x3323;

    constexpr uint16_t NEW_TABLE_ADDRESS = 0x12A5; // both bytes differ from the content of an erased user EEPROM

    /** A setter of a table address, its getter and the address of its low byte in the SYSTEM B user EEPROM */
    struct TableAddressCase
    {
        const char* name;
        uint32_t lowByteAddress;
        void (*set)(UserEepromBCU2& eeprom, uint16_t value);
        uint16_t (*get)(const UserEepromBCU2& eeprom);
    };

    const TableAddressCase TABLE_ADDRESS_CASES[] = {
            {"setAddrTabAddr", ADDR_TAB_ADDR_LOW_ADDRESS,
             [](UserEepromBCU2& eeprom, const uint16_t value) { eeprom.setAddrTabAddr(value); },
             [](const UserEepromBCU2& eeprom) -> uint16_t { return eeprom.addrTabAddr(); }},
            {"setAssocTabAddr", ASSOC_TAB_ADDR_LOW_ADDRESS,
             [](UserEepromBCU2& eeprom, const uint16_t value) { eeprom.setAssocTabAddr(value); },
             [](const UserEepromBCU2& eeprom) -> uint16_t { return eeprom.assocTabAddr(); }},
    };

    /** @return the offset from the start at which the BCU2 layout (of MASK0701) keeps the field of @p tableCase */
    uint32_t bcu2LayoutOffset(const TableAddressCase& tableCase)
    {
        IAP_Init_Flash(0xFF);
        UserEepromMASK0701 mask0701;
        const std::vector<uint8_t> before = memoryContent(mask0701);
        tableCase.set(mask0701, NEW_TABLE_ADDRESS);
        const std::vector<uint32_t> changed = changedAddresses(mask0701, before);
        REQUIRE(changed.size() == 2);
        return changed[0] - mask0701.startAddr();
    }
} // namespace

TEST_CASE("UserEepromSYSTEMB table address setters write low byte first at the SYSTEM B addresses",
          "[userEepromSYSTEMB]")
{
    for (const auto& tableCase : TABLE_ADDRESS_CASES)
    {
        INFO(tableCase.name);
        IAP_Init_Flash(0xFF);
        UserEepromSYSTEMB eeprom;
        const std::vector<uint8_t> before = memoryContent(eeprom);

        tableCase.set(eeprom, NEW_TABLE_ADDRESS); // through the BCU2 interface, like the writers of the lib

        CHECK(changedAddresses(eeprom, before) ==
              std::vector<uint32_t> {tableCase.lowByteAddress, tableCase.lowByteAddress + 1});
        CHECK(eeprom.getUInt8(tableCase.lowByteAddress) == lowByte(NEW_TABLE_ADDRESS));
        CHECK(eeprom.getUInt8(tableCase.lowByteAddress + 1) == highByte(NEW_TABLE_ADDRESS));
        CHECK(tableCase.get(eeprom) == NEW_TABLE_ADDRESS);
        CHECK_FALSE(eeprom.isModified());
    }
}

TEST_CASE("UserEepromSYSTEMB table address setters leave the BCU2 offsets untouched", "[userEepromSYSTEMB]")
{
    for (const auto& tableCase : TABLE_ADDRESS_CASES)
    {
        INFO(tableCase.name);
        const uint32_t bcu2Offset = bcu2LayoutOffset(tableCase);

        IAP_Init_Flash(0xFF);
        UserEepromSYSTEMB eeprom;
        const uint32_t bcu2Address = eeprom.startAddr() + bcu2Offset;
        REQUIRE(bcu2Address != tableCase.lowByteAddress); // else the test would show nothing
        const uint8_t lowBefore = eeprom.getUInt8(bcu2Address);
        const uint8_t highBefore = eeprom.getUInt8(bcu2Address + 1);

        tableCase.set(eeprom, NEW_TABLE_ADDRESS);

        CHECK(eeprom.getUInt8(bcu2Address) == lowBefore);
        CHECK(eeprom.getUInt8(bcu2Address + 1) == highBefore);
    }
}
