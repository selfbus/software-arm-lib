/*
 * Tests for the setters of the BCU1 user EEPROM (userEepromBCU1.h)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "test_user_eeprom.h"

#include <cstdint>
#include <iap_emu.h>
#include <sblib/eib/userEepromBCU1.h>
#include <vector>

#include <catch.hpp> // If possible, include catch.hpp as last header

namespace
{
    // Addresses of the BCU1 EEPROM (KNX 09_04_01 3.1.10.3.1, Figure 4 p. 13)
    constexpr uint32_t DEV_TYP_HIGH_ADDRESS = 0x0105; //!< DevTyp $0105-$0106, high byte first
    constexpr uint32_t DEV_TYP_LOW_ADDRESS = 0x0106;
    constexpr uint32_t VERSION_ADDRESS = 0x0107;
    constexpr uint32_t PEI_TYPE_ADDRESS = 0x0109; //!< PEI_Type expected
    constexpr uint32_t PORT_ADDR_ADDRESS = 0x010C;
    constexpr uint32_t RUN_ERROR_ADDRESS = 0x010D;

    // The address table starts at $0116 with its length, the individual address follows high byte first
    // (KNX 03_05_01 4.16.3.1 and 4.16.3.2)
    constexpr uint32_t OWN_ADDRESS_HIGH_ADDRESS = 0x0117;
    constexpr uint32_t OWN_ADDRESS_LOW_ADDRESS = 0x0118;

    /** A setter of one byte, the address it has to write and the getter of the field */
    struct ByteSetterCase
    {
        const char* name;
        uint32_t address;
        void (*set)(UserEepromBCU1& eeprom, uint8_t value);
        uint8_t (*get)(const UserEepromBCU1& eeprom);
    };

    const ByteSetterCase BYTE_SETTER_CASES[] = {
            {"setDeviceTypeH", DEV_TYP_HIGH_ADDRESS,
             [](UserEepromBCU1& eeprom, const uint8_t value) { eeprom.setDeviceTypeH(value); },
             [](const UserEepromBCU1& eeprom) -> uint8_t { return eeprom.deviceTypeH(); }},
            {"setDeviceTypeL", DEV_TYP_LOW_ADDRESS,
             [](UserEepromBCU1& eeprom, const uint8_t value) { eeprom.setDeviceTypeL(value); },
             [](const UserEepromBCU1& eeprom) -> uint8_t { return eeprom.deviceTypeL(); }},
            {"setVersion", VERSION_ADDRESS,
             [](UserEepromBCU1& eeprom, const uint8_t value) { eeprom.setVersion(value); },
             [](const UserEepromBCU1& eeprom) -> uint8_t { return eeprom.version(); }},
            {"setAppPeiType", PEI_TYPE_ADDRESS,
             [](UserEepromBCU1& eeprom, const uint8_t value) { eeprom.setAppPeiType(value); },
             [](const UserEepromBCU1& eeprom) -> uint8_t { return eeprom.appPeiType(); }},
            {"setPortADDR", PORT_ADDR_ADDRESS,
             [](UserEepromBCU1& eeprom, const uint8_t value) { eeprom.setPortADDR(value); },
             [](const UserEepromBCU1& eeprom) -> uint8_t { return eeprom.portADDR(); }},
            {"setRunError", RUN_ERROR_ADDRESS,
             [](UserEepromBCU1& eeprom, const uint8_t value) { eeprom.setRunError(value); },
             [](const UserEepromBCU1& eeprom) -> uint8_t { return eeprom.runError(); }},
    };
} // namespace

TEST_CASE("UserEepromBCU1 byte setters write only the byte of their field", "[userEepromBCU1]")
{
    constexpr uint8_t NEW_VALUE = 0xA5; // differs from the content of an erased user EEPROM

    for (const auto& [name, address, set, get]: BYTE_SETTER_CASES)
    {
        INFO(name);
        IAP_Init_Flash(0xFF);
        UserEepromBCU1 eeprom;
        const std::vector<uint8_t> before = memoryContent(eeprom);

        set(eeprom, NEW_VALUE);

        CHECK(changedAddresses(eeprom, before) == std::vector<uint32_t>{address});
        CHECK(eeprom.getUInt8(address) == NEW_VALUE);
        CHECK(get(eeprom) == NEW_VALUE);
        CHECK_FALSE(eeprom.isModified());
    }
}

TEST_CASE("UserEepromBCU1 setOwnAddressInAddrTable writes the individual address high byte first", "[userEepromBCU1]")
{
    constexpr uint16_t OWN_ADDRESS = 0x11C3;

    IAP_Init_Flash(0xFF);
    UserEepromBCU1 eeprom;
    const std::vector<uint8_t> before = memoryContent(eeprom);

    eeprom.setOwnAddressInAddrTable(OWN_ADDRESS);

    CHECK(changedAddresses(eeprom, before) == std::vector<uint32_t>{OWN_ADDRESS_HIGH_ADDRESS, OWN_ADDRESS_LOW_ADDRESS});
    CHECK(eeprom.getUInt16(OWN_ADDRESS_HIGH_ADDRESS) == OWN_ADDRESS);
    CHECK(eeprom.addrTab()[0] == 0x11);
    CHECK(eeprom.addrTab()[1] == 0xC3);
    CHECK_FALSE(eeprom.isModified());
}
