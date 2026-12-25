/*
 * Tests for the write API of the user RAM (userRam.h)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include <cstdint>
#include <sblib/eib/userRamBCU1.h>

#include <catch.hpp> // If possible, include catch.hpp as last header

namespace
{
    // SystemState of the BCU1 RAM (KNX 09_04_01 3.1.10.2.1.1, p. 11)
    constexpr uint32_t SYSTEM_STATE_ADDRESS = 0x0060;
} // namespace

TEST_CASE("UserRam setUInt8 at the system state sets the status", "[userRam]")
{
    UserRamBCU1 userRam;

    REQUIRE(userRam.setUInt8(SYSTEM_STATE_ADDRESS, 0x2E));
    CHECK(userRam.status() == 0x2E);
}

TEST_CASE("UserRam write across the system state sets the status and the bytes around it", "[userRam]")
{
    UserRamBCU1 userRam;
    const uint8_t data[] = {0x11, 0x22, 0x33};

    REQUIRE(userRam.write(SYSTEM_STATE_ADDRESS - 1, data, sizeof(data)));
    CHECK(userRam.getUInt8(SYSTEM_STATE_ADDRESS - 1) == 0x11);
    CHECK(userRam.status() == 0x22);
    CHECK(userRam.getUInt8(SYSTEM_STATE_ADDRESS + 1) == 0x33);
}

TEST_CASE("UserRam write outside of the user RAM is rejected", "[userRam]")
{
    UserRamBCU1 userRam;
    const uint8_t data[] = {0x11, 0x22};

    CHECK_FALSE(userRam.write(userRam.endAddr(), data, sizeof(data)));
    CHECK_FALSE(userRam.setUInt8(userRam.endAddr() + 1, 0x11));
}
