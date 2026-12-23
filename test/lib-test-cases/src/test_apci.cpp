/**************************************************************************//**
 * @addtogroup SBLIB_MAIN_GROUP Selfbus KNX-Library
 * @defgroup SBLIB_SUB_GROUP_TEST KNX APCI Unit Test
 * @ingroup SBLIB_MAIN_GROUP
 * @brief   Unit tests of the A_Memory accessors in apci.h
 *
 * @{
 *
 * @file   test_apci.cpp
 ******************************************************************************/

/*
 This program is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License version 3 as
 published by the Free Software Foundation.
 ---------------------------------------------------------------------------*/

#include "sblib/eib/apci.h"
#include <algorithm>
#include <iterator>

#include <catch.hpp> // If possible, include catch.hpp as last header

namespace
{
    constexpr uint8_t TEST_TELEGRAM_SIZE = 24;

    // A_Memory_Read-PDU, A_Memory_Response-PDU and A_Memory_Write-PDU (KNX spec 2.1 3/3/7 3.5.3, 3.5.4):
    // octet 7 holds the APCI bits 7..6 and the 6 bit number, octets 8 and 9 the address, data from octet 10
    constexpr uint8_t SPEC_NUMBER_OCTET = 7;
    constexpr uint8_t SPEC_NUMBER_MASK = 0x3f;
    constexpr uint8_t SPEC_ADDRESS_HIGH_OCTET = 8;
    constexpr uint8_t SPEC_ADDRESS_LOW_OCTET = 9;
    constexpr uint8_t SPEC_FIRST_DATA_OCTET = 10;
    // number <= maximum APDU length - 3, the maximum APDU length of a standard frame is 15 (KNX spec 2.1 3/5/1 4.3.7)
    constexpr uint8_t SPEC_MAX_NUMBER_STANDARD_FRAME = 12;
}

TEST_CASE("APCI memory constants", "[SBLIB][KNX][APCI]")
{
    REQUIRE(APCI_LOW_BYTE == SPEC_NUMBER_OCTET);
    REQUIRE(APCI_ADDITIONAL_DATA_Msk == SPEC_NUMBER_MASK);
    REQUIRE(APCI_MEMORY_ADDRESS_HIGH_BYTE == SPEC_ADDRESS_HIGH_OCTET);
    REQUIRE(APCI_MEMORY_ADDRESS_LOW_BYTE == SPEC_ADDRESS_LOW_OCTET);
    REQUIRE(APCI_MEMORY_DATA_OFFSET == SPEC_FIRST_DATA_OCTET);
    REQUIRE(APCI_MEMORY_MAX_NUMBER == SPEC_MAX_NUMBER_STANDARD_FRAME);
}

TEST_CASE("APCI memory number", "[SBLIB][KNX][APCI]")
{
    const uint8_t number = GENERATE(as<uint8_t>(), 0, 12, 13, 63);
    const uint8_t fill = GENERATE(as<uint8_t>(), 0x00, 0xFF);
    INFO("number " << static_cast<int>(number) << ", fill " << static_cast<int>(fill));

    uint8_t telegram[TEST_TELEGRAM_SIZE];
    std::fill(std::begin(telegram), std::end(telegram), fill);
    uint8_t expected[TEST_TELEGRAM_SIZE];
    std::fill(std::begin(expected), std::end(expected), fill);
    // the APCI bits 7..6 in the same octet are kept
    expected[SPEC_NUMBER_OCTET] = static_cast<uint8_t>((fill & ~SPEC_NUMBER_MASK) | number);

    setApciMemoryNumber(telegram, number);

    REQUIRE(std::equal(std::begin(telegram), std::end(telegram), std::begin(expected)));
    REQUIRE(apciMemoryNumber(telegram) == number);
}

TEST_CASE("APCI memory number outside the 6 bit", "[SBLIB][KNX][APCI]")
{
    // only the lower 6 bits of the new number are used, the APCI bits 7..6 are kept
    const auto [number, expectedNumber] = GENERATE(table<uint8_t, uint8_t>({{0xFF, 0x3F}, {64, 0}}));
    const uint8_t fill = GENERATE(as<uint8_t>(), 0x00, 0xFF);
    INFO("number " << static_cast<int>(number) << ", fill " << static_cast<int>(fill));

    uint8_t telegram[TEST_TELEGRAM_SIZE];
    std::fill(std::begin(telegram), std::end(telegram), fill);
    uint8_t expected[TEST_TELEGRAM_SIZE];
    std::fill(std::begin(expected), std::end(expected), fill);
    expected[SPEC_NUMBER_OCTET] = static_cast<uint8_t>((fill & ~SPEC_NUMBER_MASK) | expectedNumber);

    setApciMemoryNumber(telegram, number);

    REQUIRE(std::equal(std::begin(telegram), std::end(telegram), std::begin(expected)));
    REQUIRE(apciMemoryNumber(telegram) == expectedNumber);
}

TEST_CASE("APCI memory address", "[SBLIB][KNX][APCI]")
{
    const uint16_t address = GENERATE(as<uint16_t>(), 0x0000, 0x0105, 0xFFFF);
    const uint8_t fill = GENERATE(as<uint8_t>(), 0x00, 0xFF);
    INFO("address " << address << ", fill " << static_cast<int>(fill));

    uint8_t telegram[TEST_TELEGRAM_SIZE];
    std::fill(std::begin(telegram), std::end(telegram), fill);
    uint8_t expected[TEST_TELEGRAM_SIZE];
    std::fill(std::begin(expected), std::end(expected), fill);
    expected[SPEC_ADDRESS_HIGH_OCTET] = static_cast<uint8_t>(address >> 8);
    expected[SPEC_ADDRESS_LOW_OCTET] = static_cast<uint8_t>(address);

    setApciMemoryAddress(telegram, address);

    REQUIRE(std::equal(std::begin(telegram), std::end(telegram), std::begin(expected)));
    REQUIRE(apciMemoryAddress(telegram) == address);
}

TEST_CASE("APCI memory data", "[SBLIB][KNX][APCI]")
{
    uint8_t telegram[TEST_TELEGRAM_SIZE] = {};

    REQUIRE(apciMemoryData(telegram) == &telegram[SPEC_FIRST_DATA_OCTET]);
}

/** @}*/
