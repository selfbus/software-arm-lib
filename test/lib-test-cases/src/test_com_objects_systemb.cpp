/*
 * Unit tests for class ComObjectsSYSTEMB
 *
 * Table layouts of System B (mask 07B0h) from the KNX Standard v3.0.0, 03_05_01 Resources:
 * group address table 4.16.8.2.4 (Table 78), association table 4.17.5.2.5 (Table 82, Figure 59),
 * group object table 4.18.6.2.4.1.1 (Table 86, Table 87).
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include <sblib/eib/systemb.h>
#include <sblib/eib/apci.h>
#include <sblib/eib/bcu_const.h>
#include <sblib/bits.h>
#include <sblib/utils.h>
#include <initializer_list>
#include <iap_emu.h>
#include <catch.hpp> // If possible, include catch.hpp as last header

namespace
{
    constexpr uint8_t ERASED_FLASH = 0xff;

    // Location of the group object table in the user EEPROM of System B (0x3300 to 0x3eff)
    constexpr uint16_t OBJECT_TABLE_ADDRESS = 0x3700;

    // Table 86: 2 octets length, then one 2 octet descriptor per group object, starting with ASAP 1
    constexpr uint16_t OBJECT_TABLE_LENGTH_SIZE = 2;
    constexpr uint16_t OBJECT_DESCRIPTOR_SIZE = 2;
    constexpr uint16_t FIRST_ASAP = 1;

    // Table 87: the high octet of a descriptor holds the flags, the low octet the value field type
    constexpr uint8_t OBJECT_FLAGS = COMCONF_TRANS | COMCONF_WRITE | COMCONF_READ | COMCONF_COMM | COMCONF_PRIO_LOW;
    constexpr uint8_t OBJECT_TYPE = BYTE_1;
    constexpr uint8_t OBJECT_VALUE = 0x5a;

    // Table 86 has no pointer to the RAM flags table, ComObjectsSYSTEMB::objectFlagsTable() takes it from the
    // octets 1 and 2 of the table. With a low octet 7 of the length and OBJECT_FLAGS it is in user RAM.
    constexpr uint16_t FEW_OBJECTS = 7;
    constexpr uint16_t MANY_OBJECTS = 0x0107;

    // Locations of the group address and the association table in the user EEPROM
    constexpr uint16_t ADDR_TABLE_ADDRESS = 0x3a00;
    constexpr uint16_t ASSOC_TABLE_ADDRESS = 0x3d00;

    // Table 78: 2 octets length, then one 2 octet group address per TSAP, starting with TSAP 1
    constexpr uint16_t ADDR_TABLE_LENGTH_SIZE = 2;
    constexpr uint16_t GROUP_ADDRESS_SIZE = 2;
    constexpr uint16_t FIRST_TSAP = 1;
    constexpr uint16_t GROUP_ADDRESS_BASE = 0x0800;

    // Table 82: 2 octets length, then associations of 2 octets TSAP and 2 octets ASAP
    constexpr uint16_t ASSOC_TABLE_LENGTH_SIZE = 2;
    constexpr uint16_t ASSOC_TSAP_SIZE = 2;
    constexpr uint16_t ASSOCIATION_SIZE = 4;

    // 03_03_07 3.1.3 Figure 7: the data of an A_GroupValue_Write-PDU follow the APCI
    constexpr int GROUP_VALUE_DATA_OCTET = APCI_LOW_BYTE + 1;

    constexpr uint8_t FIRST_VALUE = 0x11;
    constexpr uint8_t LAST_VALUE = 0x77;

    struct Association
    {
        uint16_t tsap;
        uint16_t asap;
    };

    uint16_t groupAddress(const uint16_t tsap)
    {
        return (GROUP_ADDRESS_BASE + tsap);
    }

    struct SystemBDevice
    {
        SYSTEMB bcu;

        SystemBDevice()
        {
            bcu.userEeprom->commsTabAddr() = OBJECT_TABLE_ADDRESS;
            bcu.userEeprom->addrTabAddr() = ADDR_TABLE_ADDRESS;
            bcu.userEeprom->assocTabAddr() = ASSOC_TABLE_ADDRESS;
        }

        void writeWord(const uint16_t address, const uint16_t value)
        {
            *bcu.userMemoryPtr(address) = HIGH_BYTE(value);
            *bcu.userMemoryPtr(address + 1) = lowByte(value);
        }

        void setObjects(const uint16_t count)
        {
            writeWord(OBJECT_TABLE_ADDRESS, count);
            for (uint16_t asap = FIRST_ASAP; asap <= count; ++asap)
            {
                const uint16_t descriptor =
                        OBJECT_TABLE_ADDRESS + OBJECT_TABLE_LENGTH_SIZE + (asap - FIRST_ASAP) * OBJECT_DESCRIPTOR_SIZE;
                writeWord(descriptor, makeWord(OBJECT_FLAGS, OBJECT_TYPE));
            }
        }

        void setAddresses(const uint16_t count)
        {
            writeWord(ADDR_TABLE_ADDRESS, count);
            for (uint16_t tsap = FIRST_TSAP; tsap <= count; ++tsap)
            {
                const uint16_t entry =
                        ADDR_TABLE_ADDRESS + ADDR_TABLE_LENGTH_SIZE + (tsap - FIRST_TSAP) * GROUP_ADDRESS_SIZE;
                writeWord(entry, groupAddress(tsap));
            }
        }

        void setAssociations(const std::initializer_list<Association> associations)
        {
            writeWord(ASSOC_TABLE_ADDRESS, associations.size());
            uint16_t entry = ASSOC_TABLE_ADDRESS + ASSOC_TABLE_LENGTH_SIZE;
            for (const auto& [tsap, asap]: associations)
            {
                writeWord(entry, tsap);
                writeWord(entry + ASSOC_TSAP_SIZE, asap);
                entry += ASSOCIATION_SIZE;
            }
        }

        void receiveGroupWrite(const uint16_t address, const uint8_t value)
        {
            uint8_t telegram[TelegramBufferSize] = {};
            setApciCommand(telegram, APCI_GROUP_VALUE_WRITE_PDU, 0);
            telegram[GROUP_VALUE_DATA_OCTET] = value;
            bcu.comObjects->processGroupTelegram(address, APCI_GROUP_VALUE_WRITE_PDU, telegram);
        }
    };
} // namespace

TEST_CASE("ComObjectsSYSTEMB reads the number of group objects with 2 octets", "[com_objects_systemb]")
{
    IAP_Init_Flash(ERASED_FLASH);
    SystemBDevice device;
    ComObjects* comObjects = device.bcu.comObjects;

    SECTION("less than 256 group objects")
    {
        device.setObjects(FEW_OBJECTS);
        const int lastObject = FEW_OBJECTS - 1;
        comObjects->objectUpdate(lastObject, OBJECT_VALUE);
        CHECK(comObjects->nextUpdatedObject() == lastObject);
    }

    SECTION("256 and more group objects")
    {
        device.setObjects(MANY_OBJECTS);
        const int lastObject = MANY_OBJECTS - 1;
        comObjects->objectUpdate(lastObject, OBJECT_VALUE);
        CHECK(comObjects->nextUpdatedObject() == lastObject);
    }
}

TEST_CASE("ComObjectsSYSTEMB updates the group object ASAP - 1 of an association", "[com_objects_systemb]")
{
    IAP_Init_Flash(ERASED_FLASH);
    SystemBDevice device;
    ComObjects* comObjects = device.bcu.comObjects;
    constexpr uint16_t ADDRESS_COUNT = 2;
    constexpr uint16_t LAST_TSAP = FIRST_TSAP + 1;
    constexpr int FIRST_OBJECT = FIRST_ASAP - 1;
    constexpr int LAST_OBJECT = FEW_OBJECTS - 1;

    device.setObjects(FEW_OBJECTS);
    device.setAddresses(ADDRESS_COUNT);
    device.setAssociations({{FIRST_TSAP, FIRST_ASAP}, {LAST_TSAP, FEW_OBJECTS}});

    SECTION("first group object")
    {
        device.receiveGroupWrite(groupAddress(FIRST_TSAP), FIRST_VALUE);
        CHECK(comObjects->objectRead(FIRST_OBJECT) == FIRST_VALUE);
        CHECK(comObjects->objectRead(LAST_OBJECT) == 0);
    }

    SECTION("last group object")
    {
        device.receiveGroupWrite(groupAddress(LAST_TSAP), LAST_VALUE);
        CHECK(comObjects->objectRead(FIRST_OBJECT) == 0);
        CHECK(comObjects->objectRead(LAST_OBJECT) == LAST_VALUE);
    }

    SECTION("ASAP behind the group object table")
    {
        constexpr uint16_t ASAP_BEHIND_TABLE = FEW_OBJECTS + 1;
        constexpr int OBJECT_BEHIND_TABLE = ASAP_BEHIND_TABLE - 1;
        device.setObjects(ASAP_BEHIND_TABLE);
        device.writeWord(OBJECT_TABLE_ADDRESS, FEW_OBJECTS); // the descriptor behind the table stays in memory
        device.setAssociations({{FIRST_TSAP, ASAP_BEHIND_TABLE}});

        device.receiveGroupWrite(groupAddress(FIRST_TSAP), FIRST_VALUE);
        CHECK(comObjects->objectRead(OBJECT_BEHIND_TABLE) == 0);
        CHECK(comObjects->objectRead(LAST_OBJECT) == 0);
    }

    SECTION("ASAP 0")
    {
        constexpr uint16_t ASAP_ZERO = FIRST_ASAP - 1;
        device.setAssociations({{FIRST_TSAP, ASAP_ZERO}});

        device.receiveGroupWrite(groupAddress(FIRST_TSAP), FIRST_VALUE);
        CHECK(comObjects->objectRead(FIRST_OBJECT) == 0);
        CHECK(comObjects->objectRead(LAST_OBJECT) == 0);
    }
}

TEST_CASE("ComObjectsSYSTEMB sends on the group address of the first association of the ASAP", "[com_objects_systemb]")
{
    IAP_Init_Flash(ERASED_FLASH);
    SystemBDevice device;
    ComObjects* comObjects = device.bcu.comObjects;
    constexpr int SENDING_OBJECT = FIRST_ASAP - 1;
    constexpr uint16_t LISTENING_ASAP = FIRST_ASAP + 2;
    constexpr int LISTENING_OBJECT = LISTENING_ASAP - 1;
    constexpr uint16_t OTHER_ASAP = FIRST_ASAP + 1;
    constexpr int OTHER_OBJECT = OTHER_ASAP - 1;

    device.setObjects(FEW_OBJECTS);

    SECTION("less than 256 group addresses")
    {
        constexpr uint16_t ADDRESS_COUNT = 3;
        constexpr uint16_t SENDING_TSAP = FIRST_TSAP + 1;
        constexpr uint16_t LAST_TSAP = ADDRESS_COUNT;
        device.setAddresses(ADDRESS_COUNT);
        device.setAssociations({{FIRST_TSAP, OTHER_ASAP},
                                {SENDING_TSAP, FIRST_ASAP},
                                {LAST_TSAP, FIRST_ASAP},
                                {SENDING_TSAP, LISTENING_ASAP}});

        comObjects->objectWrite(SENDING_OBJECT, FIRST_VALUE);
        REQUIRE(comObjects->sendNextGroupTelegram());
        CHECK(comObjects->objectRead(LISTENING_OBJECT) == FIRST_VALUE);
        CHECK(comObjects->objectRead(OTHER_OBJECT) == 0);
    }

    SECTION("256 and more group addresses")
    {
        constexpr uint16_t ADDRESS_COUNT = 300;
        device.setAddresses(ADDRESS_COUNT);
        device.setAssociations({{ADDRESS_COUNT, FIRST_ASAP}, {ADDRESS_COUNT, LISTENING_ASAP}});

        comObjects->objectWrite(SENDING_OBJECT, FIRST_VALUE);
        REQUIRE(comObjects->sendNextGroupTelegram());
        CHECK(comObjects->objectRead(LISTENING_OBJECT) == FIRST_VALUE);
    }
}
