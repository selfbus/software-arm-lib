/*
 * Unit tests for class PropertiesSYSTEMB
 *
 * PID_HARDWARE_TYPE from the KNX Standard v3.0.0, 03_05_01 Resources, 4.3.28: PDT_GENERIC_06, the high octet
 * comes first. A_PropertyValue_Write-PDU from 03_03_07 Application Layer, 3.4.4.2 Figure 48: data from octet 12.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include <sblib/eib/systemb.h>
#include <sblib/eib/bcu_const.h>
#include <algorithm>
#include <array>
#include <iap_emu.h>
#include <catch.hpp> // If possible, include catch.hpp as last header

namespace
{
    constexpr uint8_t ERASED_FLASH = 0xff;

    constexpr int PROPERTY_DATA_OCTET = 12;
    constexpr int ONE_ELEMENT = 1;
    constexpr int FIRST_ELEMENT = 1;

    constexpr size_t HARDWARE_TYPE_SIZE = 6; // PDT_GENERIC_06
    constexpr std::array<uint8_t, HARDWARE_TYPE_SIZE> HARDWARE_TYPE = {0x00, 0x12, 0x34, 0x56, 0x78, 0x9a};
} // namespace

TEST_CASE("PropertiesSYSTEMB reads a written byte array property in telegram order", "[properties_systemb]")
{
    IAP_Init_Flash(ERASED_FLASH);
    SYSTEMB bcu;
    std::copy(HARDWARE_TYPE.begin(), HARDWARE_TYPE.end(), bcu.bus->telegram + PROPERTY_DATA_OCTET);

    uint8_t writeResponse[TelegramBufferSize] = {};
    REQUIRE(bcu.properties->propertyValueWriteTelegram(OT_DEVICE, PID_HARDWARE_TYPE, ONE_ELEMENT, FIRST_ELEMENT,
                                                       writeResponse));
    CHECK(std::equal(HARDWARE_TYPE.begin(), HARDWARE_TYPE.end(), writeResponse + PROPERTY_DATA_OCTET));

    uint8_t readResponse[TelegramBufferSize] = {};
    REQUIRE(bcu.properties->propertyValueReadTelegram(OT_DEVICE, PID_HARDWARE_TYPE, ONE_ELEMENT, FIRST_ELEMENT,
                                                      readResponse));
    CHECK(std::equal(HARDWARE_TYPE.begin(), HARDWARE_TYPE.end(), readResponse + PROPERTY_DATA_OCTET));
}
