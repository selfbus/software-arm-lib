/*
 * Tests for the setters of the BCU2 user EEPROM (userEepromBCU2.h)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "test_user_eeprom.h"

#include <algorithm>
#include <cstdint>
#include <iap_emu.h>
#include <sblib/eib/propertiesBCU2.h>
#include <sblib/eib/userEepromBCU2.h>
#include <vector>

#include <catch.hpp> // If possible, include catch.hpp as last header

namespace
{
    // AP Manufacturer $103/$104 of the BCU2 EEPROM (KNX 09_04_01 5.1.2.12.5.1 p. 46)
    constexpr uint32_t AP_MANUFACTURER_HIGH_ADDRESS = 0x0103;
    constexpr uint32_t AP_MANUFACTURER_LOW_ADDRESS = 0x0104;

    // The fields of the system interface objects lie in "System" $0470-$04DF
    // (KNX 09_04_01 5.1.2.12.5, Figure 20 p. 46).
    // The standard doesn't define their layout inside of it, so the tests read them back through the getters.
    constexpr uint32_t SYSTEM_AREA_START = 0x0470;
    constexpr uint32_t SYSTEM_AREA_END = 0x04DF;

    /** @return true if all @p addresses lie in the system area of the BCU2 EEPROM */
    bool inSystemArea(const std::vector<uint32_t>& addresses)
    {
        return std::all_of(addresses.begin(), addresses.end(), [](const uint32_t address)
                           { return (address >= SYSTEM_AREA_START) && (address <= SYSTEM_AREA_END); });
    }

    /** A setter of a 16 bit field and its getter */
    struct WordSetterCase
    {
        const char* name;
        void (*set)(UserEepromBCU2& eeprom, uint16_t value);
        uint16_t (*get)(const UserEepromBCU2& eeprom);
    };

    const WordSetterCase WORD_SETTER_CASES[] = {
            {"setCommsTabAddr", [](UserEepromBCU2& eeprom, const uint16_t value) { eeprom.setCommsTabAddr(value); },
             [](const UserEepromBCU2& eeprom) -> uint16_t { return eeprom.commsTabAddr(); }},
            {"setCommsSeg0Addr", [](UserEepromBCU2& eeprom, const uint16_t value) { eeprom.setCommsSeg0Addr(value); },
             [](const UserEepromBCU2& eeprom) -> uint16_t { return eeprom.commsSeg0Addr(); }},
            {"setCommsSeg1Addr", [](UserEepromBCU2& eeprom, const uint16_t value) { eeprom.setCommsSeg1Addr(value); },
             [](const UserEepromBCU2& eeprom) -> uint16_t { return eeprom.commsSeg1Addr(); }},
            {"setEibObjAddr", [](UserEepromBCU2& eeprom, const uint16_t value) { eeprom.setEibObjAddr(value); },
             [](const UserEepromBCU2& eeprom) -> uint16_t { return eeprom.eibObjAddr(); }},
            {"setAddrTabAddr", [](UserEepromBCU2& eeprom, const uint16_t value) { eeprom.setAddrTabAddr(value); },
             [](const UserEepromBCU2& eeprom) -> uint16_t { return eeprom.addrTabAddr(); }},
            {"setAssocTabAddr", [](UserEepromBCU2& eeprom, const uint16_t value) { eeprom.setAssocTabAddr(value); },
             [](const UserEepromBCU2& eeprom) -> uint16_t { return eeprom.assocTabAddr(); }},
    };
} // namespace

TEST_CASE("UserEepromBCU2 setManufacturerH and setManufacturerL write the AP manufacturer", "[userEepromBCU2]")
{
    IAP_Init_Flash(0xFF);
    UserEepromBCU2 eeprom;
    const std::vector<uint8_t> before = memoryContent(eeprom);

    eeprom.setManufacturerH(0x00);
    eeprom.setManufacturerL(0x83);
    CHECK(changedAddresses(eeprom, before) == std::vector<uint32_t>{AP_MANUFACTURER_LOW_ADDRESS});

    eeprom.setManufacturerH(0x12);
    CHECK(changedAddresses(eeprom, before) ==
          std::vector<uint32_t>{AP_MANUFACTURER_HIGH_ADDRESS, AP_MANUFACTURER_LOW_ADDRESS});
    CHECK(eeprom.getUInt16(AP_MANUFACTURER_HIGH_ADDRESS) == 0x1283);
    CHECK(eeprom.manufacturerH() == 0x12);
    CHECK(eeprom.manufacturerL() == 0x83);
}

TEST_CASE("UserEepromBCU2 16 bit setters write two bytes in the system area", "[userEepromBCU2]")
{
    constexpr uint16_t NEW_VALUE = 0x12A5; // both bytes differ from the content of an erased user EEPROM

    for (const auto& [name, set, get]: WORD_SETTER_CASES)
    {
        INFO(name);
        IAP_Init_Flash(0xFF);
        UserEepromBCU2 eeprom;
        const std::vector<uint8_t> before = memoryContent(eeprom);

        set(eeprom, NEW_VALUE);

        const std::vector<uint32_t> changed = changedAddresses(eeprom, before);
        REQUIRE(changed.size() == 2);
        CHECK(changed[1] == changed[0] + 1);
        CHECK(inSystemArea(changed));
        CHECK(get(eeprom) == NEW_VALUE);
        CHECK_FALSE(eeprom.isModified());
    }
}

TEST_CASE("UserEepromBCU2 byte setters of the system area write one byte", "[userEepromBCU2]")
{
    constexpr uint8_t NEW_VALUE = 0xA5;

    IAP_Init_Flash(0xFF);
    UserEepromBCU2 eeprom;

    SECTION("setEibObjCount")
    {
        const std::vector<uint8_t> before = memoryContent(eeprom);
        eeprom.setEibObjCount(NEW_VALUE);
        const std::vector<uint32_t> changed = changedAddresses(eeprom, before);
        CHECK(changed.size() == 1);
        CHECK(inSystemArea(changed));
        CHECK(eeprom.eibObjCount() == NEW_VALUE);
    }

    SECTION("setLoadState")
    {
        // the interface objects whose load state the lib writes
        for (const uint32_t objectIdx: {OT_ADDR_TABLE, OT_ASSOC_TABLE, OT_APPLICATION})
        {
            INFO(objectIdx);
            const std::vector<uint8_t> before = memoryContent(eeprom);
            eeprom.setLoadState(objectIdx, NEW_VALUE);
            const std::vector<uint32_t> changed = changedAddresses(eeprom, before);
            CHECK(changed.size() == 1);
            CHECK(inSystemArea(changed));
            CHECK(eeprom.loadState()[objectIdx] == NEW_VALUE);
        }
    }

    SECTION("setOrderInfo")
    {
        const uint32_t lastIndex = eeprom.orderInfoSize() - 1;
        const std::vector<uint8_t> before = memoryContent(eeprom);
        eeprom.setOrderInfo(lastIndex, NEW_VALUE);
        const std::vector<uint32_t> changed = changedAddresses(eeprom, before);
        CHECK(changed.size() == 1);
        CHECK(inSystemArea(changed));
        CHECK(eeprom.orderInfo()[lastIndex] == NEW_VALUE);
    }

    CHECK_FALSE(eeprom.isModified());
}

TEST_CASE("UserEepromBCU2 setSerial writes the whole serial number", "[userEepromBCU2]")
{
    const uint8_t serialNumber[] = {0x11, 0x83, 0x12, 0x34, 0x56, 0x78}; // no byte is 0 like the erased content
    REQUIRE(sizeof(serialNumber) == KNX_SERIAL_NUMBER_LENGTH);

    IAP_Init_Flash(0xFF);
    UserEepromBCU2 eeprom;
    const std::vector<uint8_t> before = memoryContent(eeprom);

    eeprom.setSerial(&serialNumber[0], sizeof(serialNumber));

    const std::vector<uint32_t> changed = changedAddresses(eeprom, before);
    CHECK(changed.size() == sizeof(serialNumber));
    CHECK(inSystemArea(changed));
    CHECK(std::equal(&serialNumber[0], &serialNumber[0] + sizeof(serialNumber), eeprom.serial()));
    CHECK_FALSE(eeprom.isModified());
}

TEST_CASE("UserEepromBCU2 setOrder writes the given bytes of the hardware type", "[userEepromBCU2]")
{
    const uint8_t hardwareType[] = {0x11, 0x22, 0x33, 0x44}; // shorter than the field, no byte is 0

    IAP_Init_Flash(0xFF);
    UserEepromBCU2 eeprom;
    REQUIRE(sizeof(hardwareType) < eeprom.orderSize());
    const std::vector<uint8_t> before = memoryContent(eeprom);

    eeprom.setOrder(&hardwareType[0], sizeof(hardwareType));

    const std::vector<uint32_t> changed = changedAddresses(eeprom, before);
    REQUIRE(changed.size() == sizeof(hardwareType));
    CHECK(changed.back() == changed.front() + sizeof(hardwareType) - 1);
    CHECK(inSystemArea(changed));
    CHECK(std::equal(&hardwareType[0], &hardwareType[0] + sizeof(hardwareType), eeprom.order()));
    CHECK(eeprom.order()[sizeof(hardwareType)] == 0); // the rest of the field stays unchanged
    CHECK_FALSE(eeprom.isModified());
}

TEST_CASE("UserEepromBCU2 setOrder writes the whole hardware type", "[userEepromBCU2]")
{
    IAP_Init_Flash(0xFF);
    UserEepromBCU2 eeprom;
    const std::vector<uint8_t> hardwareType(eeprom.orderSize(), 0x5A);
    const std::vector<uint8_t> before = memoryContent(eeprom);

    eeprom.setOrder(hardwareType.data(), hardwareType.size());

    CHECK(changedAddresses(eeprom, before).size() == hardwareType.size());
    CHECK(std::equal(hardwareType.begin(), hardwareType.end(), eeprom.order()));
}

TEST_CASE("UserEepromBCU2 setAppType writes the byte read by appType", "[userEepromBCU2]")
{
    IAP_Init_Flash(0xFF);
    UserEepromBCU2 eeprom;
    const std::vector<uint8_t> before = memoryContent(eeprom);

    eeprom.setAppType(0x01);

    CHECK(changedAddresses(eeprom, before).size() == 1);
    CHECK(eeprom.appType() == 0x01);
    CHECK_FALSE(eeprom.isModified());
}
