/*
 * Unit tests for class ComObjectsSYSTEMB
 *
 * Table layouts of System B (mask 07B0h) from the KNX Standard v3.0.0, 03_05_01 Resources:
 * group object table 4.18.6.2.4.1.1 (Table 86, Table 87).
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

    struct SystemBDevice
    {
        SYSTEMB bcu;

        SystemBDevice() { bcu.userEeprom->commsTabAddr() = OBJECT_TABLE_ADDRESS; }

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
