/**************************************************************************//**
 * @addtogroup SBLIB_MAIN_GROUP Selfbus KNX-Library
 * @defgroup SBLIB_SUB_GROUP_TEST KNX LPDU Unit Test
 * @ingroup SBLIB_MAIN_GROUP
 * @brief   
 * @details 
 *
 *
 * @{
 *
 * @file   test_knx_lpdu.cpp
 * @author Darthyson <darth@maptrack.de> Copyright (c) 2022
 * @bug No known bugs.
 ******************************************************************************/

/*
 This program is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License version 3 as
 published by the Free Software Foundation.
 ---------------------------------------------------------------------------*/

#include <string.h>
 
#include <catch.hpp> // If possible, include catch.hpp as last header

#include <sblib/bits.h>
#include <sblib/utils.h>
#include <sblib/eib/apci.h>
#include <sblib/eib/bcu_const.h>
#include <sblib/eib/bus_const.h>
#include <sblib/eib/knx_lpdu.h>
#include <sblib/eib/knx_tpdu.h>


const int testTelLength = 24;
unsigned char testTelegram[testTelLength];

TEST_CASE("LPDU processing","[SBLIB][KNX][LPDU]")
{
    uint8_t testByte;
    char msg[200];

    for (int i = 0; i <= 0xFF; i++)
    {
        // fill telegram with some data
        for (int j = 0; j < testTelLength; j++)
        {
            testTelegram[j] = j;
        }
        // set controlByte data
        testTelegram[0] = i;
        snprintf(msg, sizeof(msg)/sizeof(msg[0]) - 1, "LPDU controlByte=0x%02X", testTelegram[0]);
        INFO(msg);

        // now let's test some stuff
        // check for correct returned controlByte data
        REQUIRE(controlByte(testTelegram) == i);

        // set repeated flag
        testTelegram[0] = testTelegram[0] & 0b11011111; // 5.bit 0 = repeated
        REQUIRE(isRepeated(testTelegram) == true);

        // unset repeated flag
        testTelegram[0] |= 0b00100000; // 5.bit 1 = not repeated
        REQUIRE(isRepeated(testTelegram) == false);

        // check setting of repeated = false
        testTelegram[0] = i;
        testByte = testTelegram[0] | 0b00100000; // 5.bit 1 = not repeated
        setRepeated(testTelegram, false);
        REQUIRE(testByte == testTelegram[0]);

        // check setting of repeated = true
        testTelegram[0] = i;
        testByte = testTelegram[0] & 0b11011111; // 5.bit 0 = repeated
        setRepeated(testTelegram, true);
        REQUIRE(testByte == testTelegram[0]);

        // check setting and getting of priority low
        testTelegram[0] = i;
        testByte = testTelegram[0] | 0b00001100; // 2. & 3.bit set = PRIORITY_LOW
        setPriority(testTelegram, PRIORITY_LOW);
        REQUIRE(testByte == testTelegram[0]);
        REQUIRE(PRIORITY_LOW == priority(testTelegram));

        // check setting and getting of priority high
        testTelegram[0] = i;
        testByte = (testTelegram[0] | 0b00000100) & (0b11110111); // 2.bit set & 3.bit unset = PRIORITY_HIGH
        setPriority(testTelegram, PRIORITY_HIGH);
        REQUIRE(testByte == testTelegram[0]);
        REQUIRE(PRIORITY_HIGH == priority(testTelegram));

        // check setting and getting of priority alarm
        testTelegram[0] = i;
        testByte = (testTelegram[0] | 0b00001000) & (0b11111011);; // 2.bit unset & 3.bit set = PRIORITY_ALARM
        setPriority(testTelegram, PRIORITY_ALARM);
        REQUIRE(testByte == testTelegram[0]);
        REQUIRE(PRIORITY_ALARM == priority(testTelegram));

        // check setting and getting of priority system
        testTelegram[0] = i;
        testByte = testTelegram[0] & 0b11110011; // 2. & 3.bit unset = PRIORITY_SYSTEM
        setPriority(testTelegram, PRIORITY_SYSTEM);
        REQUIRE(testByte == testTelegram[0]);
        REQUIRE(PRIORITY_SYSTEM == priority(testTelegram));

        // set extended frame type
        testTelegram[0] = testTelegram[0] & 0b01111111; // 7.bit 0 = extended frame length
        REQUIRE(frameType(testTelegram) == FRAME_EXTENDED);

        // set standard frame type
        testTelegram[0] |= 0b10000000; // 7.bit 1 = standard frame length
        REQUIRE(frameType(testTelegram) == FRAME_STANDARD);

        // check setting of standard frame type
        testTelegram[0] = i;
        testByte = testTelegram[0] | 0b10000000; // 7.bit 1 = standard frame length
        setFrameType(testTelegram, FRAME_STANDARD);
        REQUIRE(testByte == testTelegram[0]);

        // check setting of extended frame type
        testTelegram[0] = i;
        testByte = testTelegram[0] & 0b01111111; // 7.bit 0 = extended frame length
        setFrameType(testTelegram, FRAME_EXTENDED);
        REQUIRE(testByte == testTelegram[0]);

    }
}

TEST_CASE("LPDU sender/destination address processing","[SBLIB][KNX][LPDU]")
{
    unsigned short addr;
    uint8_t highByte;
    uint8_t lowByte;

    // The address octets depend on the frame type, the test case before leaves an extended frame
    setFrameType(testTelegram, FRAME_STANDARD);

    for (int i = 0; i <= 255; i++)
    {
        highByte = i;
        for (int j = 0; j <= 255; j++)
        {
            lowByte = j;
            addr = (highByte << 8) | lowByte;
            setDestinationAddress(testTelegram, addr);
            // check setting of destination address
            REQUIRE(addr == ((testTelegram[3] << 8) | testTelegram[4]));
            // check getting of destination address
            REQUIRE(addr == destinationAddress(testTelegram));
            // check getting of sender address
            testTelegram[1] = highByte;
            testTelegram[2] = lowByte;
            REQUIRE(addr == senderAddress(testTelegram));
        }
    }
}

TEST_CASE("LPDU initialization","[SBLIB][KNX][LPDU]")
{
    unsigned char testTelegram[24];
    memset(testTelegram, 0, sizeof(testTelegram));
    initLpdu(testTelegram, PRIORITY_LOW, false, FRAME_STANDARD);
    REQUIRE(testTelegram[0] ==  0xbc);
}

TEST_CASE("KNX physical address parsing","[SBLIB][KNX][LPDU]")
{
    // Test default KNX address
    REQUIRE(physAddressToArea(PHY_ADDR_DEFAULT) == 15);
    REQUIRE(physAddressToLine(PHY_ADDR_DEFAULT) == 15);
    REQUIRE(physAddressToDevice(PHY_ADDR_DEFAULT) == 255);
    
    // Test broadcast address
    REQUIRE(physAddressToArea(PHY_ADDR_BROADCAST) == 0);
    REQUIRE(physAddressToLine(PHY_ADDR_BROADCAST) == 0);
    REQUIRE(physAddressToDevice(PHY_ADDR_BROADCAST) == 0);

    // Test all possible values for Area, Line, and Device
    // Area: 4 bits (0-15), Line: 4 bits (0-15), Device: 8 bits (0-255)
    for (uint8_t area = 0; area <= 15; area++)
    {
        for (uint8_t line = 0; line <= 15; line++)
        {
            for (uint16_t device = 0; device <= 255; device++)
            {
                // Construct KNX physical address: Area.Line.Device
                // Area: bits 12-15, Line: bits 8-11, Device: bits 0-7
                uint16_t address = (area << 12) | (line << 8) | device;
                
                // Verify each function extracts the correct component
                REQUIRE(physAddressToArea(address) == area);
                REQUIRE(physAddressToLine(address) == line);
                REQUIRE(physAddressToDevice(address) == device);
            }
        }
    }
}

TEST_CASE("KNX group address parsing","[SBLIB][KNX][LPDU]")
{
    // Test all possible values for main, middle, and low
    // Main: 5 bits (0-31), Middle: 3 bits (0-7), Low: 8 bits (0-255)
    for (uint8_t mainGroup = 0; mainGroup <= 31; mainGroup++)
    {
        for (uint8_t middleGroup = 0; middleGroup <= 7; middleGroup++)
        {
            for (uint16_t lowGroup = 0; lowGroup <= 255; lowGroup++)
            {
                // Construct KNX group address: main/middle/low
                // Main: bits 11-15, Line: bits 8-10, Device: bits 0-7
                uint16_t address = (mainGroup << 11) | (middleGroup << 8) | lowGroup;

                // Verify each function extracts the correct component
                REQUIRE(mainGroupAddress(address) == mainGroup);
                REQUIRE(middleGroupAddress(address) == middleGroup);
                REQUIRE(lowGroupAddress(address) == lowGroup);
            }
        }
    }
}


namespace
{
    // Frames as in KNX 03_02_02 v01.03.03: standard frame 2.2.4.1 (Figure 30, p. 27), L_Data_Extended frame 2.2.5.1
    // (Figure 33, p. 29).
    constexpr uint16_t SOURCE = 0x1102;          // 1.1.2
    constexpr uint16_t GROUP = 0x0064;           // group address 0/0/100
    constexpr uint16_t PHYSICAL = 0x1203;        // 1.2.3
    constexpr uint16_t NEW_DESTINATION = 0x0801; // group address 1/0/1

    // Control field 2.2.2 (Figure 28, p. 26): frame type in bit 7 (1 standard, 0 extended), not repeated, data frame,
    // low priority
    constexpr uint8_t STANDARD_CONTROL_LOW = SB_TEL_LONG_FRAME_FLAG | SB_TEL_REPEAT_FLAG | SB_TEL_ACK_FRAME_FLAG |
                                             SB_TEL_PRIO_FLAG;
    constexpr uint8_t EXTENDED_CONTROL_LOW = STANDARD_CONTROL_LOW & ~SB_TEL_LONG_FRAME_FLAG;

    // Octet 5 of a standard frame and the extended control field CTRLE (2.2.5.3, Figure 34, p. 29) of an extended
    // frame: address type AT in bit 7, hop count in bits 4..6
    constexpr uint8_t ADDRESS_TYPE_GROUP = T_GROUP_ADDRESS_FLAG_Msk;
    constexpr uint8_t HOP_COUNT_Pos = 4;
    constexpr uint8_t HOP_COUNT_6 = 6 << HOP_COUNT_Pos;
    constexpr uint8_t HOP_COUNT_3 = 3 << HOP_COUNT_Pos;
    constexpr uint8_t EFF_ZONE_ADDRESSED = 0x04; // CTRLE bits 0..3, EFF 0100b with AT 1: zone addressed

    // TPCI octet and A_GroupValue_Write with the 6 bit value 1 in the APCI octet (KNX 03_03_07 Annex, apci.h)
    constexpr uint8_t TPCI = T_GROUP_PDU;
    constexpr uint8_t GROUP_VALUE_ON = 1;
    constexpr uint8_t GROUP_VALUE_WRITE_ON = lowByte(APCI_GROUP_VALUE_WRITE_PDU) | GROUP_VALUE_ON;

    // APDU lengths (length field: bits 0..3 of octet 5 of a standard frame, octet 6 of an extended frame, 2.2.5.6,
    // p. 30)
    constexpr uint8_t SHORT_APDU_LENGTH = 1; // one octet behind the TPCI octet, e.g. the APCI octet with a 6 bit value
    constexpr uint8_t EXTENDED_GROUP_APDU_LENGTH = 200;

    // Source 1.1.2, destination group 0/0/100, A_GroupValue_Write (octet 5, bits 0..3: APDU length)
    constexpr uint8_t STANDARD_GROUP[] = {STANDARD_CONTROL_LOW, HIGH_BYTE(SOURCE), lowByte(SOURCE), HIGH_BYTE(GROUP),
                                          lowByte(GROUP), ADDRESS_TYPE_GROUP | HOP_COUNT_6 | SHORT_APDU_LENGTH, TPCI,
                                          GROUP_VALUE_WRITE_ON};

    // Source 1.1.2, destination 1.2.3, the longest APDU of a standard frame
    constexpr uint8_t STANDARD_PHYSICAL[] = {STANDARD_CONTROL_LOW, HIGH_BYTE(SOURCE), lowByte(SOURCE),
                                             HIGH_BYTE(PHYSICAL), lowByte(PHYSICAL),
                                             HOP_COUNT_6 | LPDU_STANDARD_MAX_APDU_LENGTH, TPCI};

    // Source 1.1.2, destination group 0/0/100, EFF 0000b
    constexpr uint8_t EXTENDED_GROUP[] = {EXTENDED_CONTROL_LOW, ADDRESS_TYPE_GROUP | HOP_COUNT_6, HIGH_BYTE(SOURCE),
                                          lowByte(SOURCE), HIGH_BYTE(GROUP), lowByte(GROUP), EXTENDED_GROUP_APDU_LENGTH,
                                          TPCI};

    // Source 1.1.2, destination 1.2.3, EFF 0000b, the longest APDU of an extended frame
    constexpr uint8_t EXTENDED_PHYSICAL[] = {EXTENDED_CONTROL_LOW, HOP_COUNT_3, HIGH_BYTE(SOURCE), lowByte(SOURCE),
                                             HIGH_BYTE(PHYSICAL), lowByte(PHYSICAL), LPDU_EXTENDED_MAX_APDU_LENGTH,
                                             TPCI};

    // Source 1.1.2, zone addressed, EFF 0100b
    constexpr uint8_t EXTENDED_ZONE[] = {EXTENDED_CONTROL_LOW, ADDRESS_TYPE_GROUP | HOP_COUNT_6 | EFF_ZONE_ADDRESSED,
                                         HIGH_BYTE(SOURCE), lowByte(SOURCE), HIGH_BYTE(GROUP), lowByte(GROUP),
                                         SHORT_APDU_LENGTH, TPCI};
} // namespace

TEST_CASE("LPDU standard frame: addresses, address type and size", "[SBLIB][KNX][LPDU]")
{
    CHECK(frameType(STANDARD_GROUP) == FRAME_STANDARD);
    CHECK(senderAddress(STANDARD_GROUP) == SOURCE);
    CHECK(destinationAddress(STANDARD_GROUP) == GROUP);
    CHECK(isGroupAddress(STANDARD_GROUP));
    CHECK(extendedFrameFormat(STANDARD_GROUP) == 0);
    CHECK(telegramSize(STANDARD_GROUP) == sizeof(STANDARD_GROUP));

    CHECK(destinationAddress(STANDARD_PHYSICAL) == PHYSICAL);
    CHECK_FALSE(isGroupAddress(STANDARD_PHYSICAL));
    CHECK(telegramSize(STANDARD_PHYSICAL) == LPDU_STANDARD_HEADER_LENGTH + LPDU_STANDARD_MAX_APDU_LENGTH);
}

TEST_CASE("LPDU extended frame: addresses, address type, frame format and size", "[SBLIB][KNX][LPDU]")
{
    CHECK(frameType(EXTENDED_GROUP) == FRAME_EXTENDED);
    CHECK(senderAddress(EXTENDED_GROUP) == SOURCE);
    CHECK(destinationAddress(EXTENDED_GROUP) == GROUP);
    CHECK(isGroupAddress(EXTENDED_GROUP));
    CHECK(extendedFrameFormat(EXTENDED_GROUP) == 0);
    CHECK(telegramSize(EXTENDED_GROUP) == LPDU_EXTENDED_HEADER_LENGTH + EXTENDED_GROUP_APDU_LENGTH);

    CHECK(destinationAddress(EXTENDED_PHYSICAL) == PHYSICAL);
    CHECK_FALSE(isGroupAddress(EXTENDED_PHYSICAL));
    CHECK(extendedFrameFormat(EXTENDED_PHYSICAL) == 0);
    CHECK(telegramSize(EXTENDED_PHYSICAL) == LPDU_EXTENDED_HEADER_LENGTH + LPDU_EXTENDED_MAX_APDU_LENGTH);

    CHECK(extendedFrameFormat(EXTENDED_ZONE) == EFF_ZONE_ADDRESSED);
}

TEST_CASE("LPDU set the addresses of a standard and an extended frame", "[SBLIB][KNX][LPDU]")
{
    uint8_t telegram[sizeof(EXTENDED_GROUP)];

    // standard frame: octets 1/2 and 3/4, octet 5 stays
    memcpy(telegram, STANDARD_GROUP, sizeof(STANDARD_GROUP));
    setSenderAddress(telegram, PHYSICAL);
    setDestinationAddress(telegram, NEW_DESTINATION);
    const uint8_t standardExpected[] = {STANDARD_CONTROL_LOW, HIGH_BYTE(PHYSICAL), lowByte(PHYSICAL),
                                        HIGH_BYTE(NEW_DESTINATION), lowByte(NEW_DESTINATION),
                                        ADDRESS_TYPE_GROUP | HOP_COUNT_6 | SHORT_APDU_LENGTH, TPCI,
                                        GROUP_VALUE_WRITE_ON};
    CHECK(memcmp(telegram, standardExpected, sizeof(standardExpected)) == 0);

    // extended frame: octets 2/3 and 4/5, CTRLE (octet 1) and the length field (octet 6) stay
    memcpy(telegram, EXTENDED_GROUP, sizeof(EXTENDED_GROUP));
    setSenderAddress(telegram, PHYSICAL);
    setDestinationAddress(telegram, NEW_DESTINATION);
    const uint8_t extendedExpected[] = {EXTENDED_CONTROL_LOW, ADDRESS_TYPE_GROUP | HOP_COUNT_6, HIGH_BYTE(PHYSICAL),
                                        lowByte(PHYSICAL), HIGH_BYTE(NEW_DESTINATION), lowByte(NEW_DESTINATION),
                                        EXTENDED_GROUP_APDU_LENGTH, TPCI};
    CHECK(memcmp(telegram, extendedExpected, sizeof(extendedExpected)) == 0);
}

TEST_CASE("LPDU telegram buffer size for the longest APDU", "[SBLIB][KNX][LPDU]")
{
    // KNX 03_02_02 v01.03.03 2.4.2, p. 38: a correct standard frame has 8..23 octets, a correct extended frame
    // 9..263 octets, each including the check octet
    CHECK(telegramBufferSize(0) == 8);                                  // shortest standard frame, no APDU octet
    CHECK(telegramBufferSize(LPDU_STANDARD_MAX_APDU_LENGTH) == 23);     // longest standard frame
    CHECK(telegramBufferSize(LPDU_STANDARD_MAX_APDU_LENGTH + 1) == 25); // shortest APDU that needs an extended frame
    CHECK(telegramBufferSize(LPDU_EXTENDED_MAX_APDU_LENGTH) == 263);    // longest extended frame
}

/** @}*/
