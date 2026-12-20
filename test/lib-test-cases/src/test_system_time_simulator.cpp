/*
 *  Unit tests for SystemTimeSimulator class
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */

#include "system_time_simulator.h"
#include <sblib/timer.h>

#include <catch.hpp>


TEST_CASE("SystemTimeSimulator::", "[system_time_simulator]") {
    SECTION("Simulate time increments as expected")
    {
        setMillis(0);
        SystemTimeSimulator sim;  // one millisecond per wait
        sim.start();
        delay(50);  // wait till 50 ms elapsed
        REQUIRE(millis() >= 50);
        sim.stop();
    }
}

TEST_CASE("SystemTimeSimulator advances the time by its increment in each wait", "[system_time_simulator]")
{
    constexpr uint32_t START_MS = 1000;
    constexpr uint32_t INCREMENT_MS = 7;
    setMillis(START_MS);
    SystemTimeSimulator sim;
    sim.setIncrement(INCREMENT_MS);
    sim.start();
    (void)elapsed(START_MS); // one wait
    REQUIRE(millis() == START_MS + INCREMENT_MS);
    sim.stop();
}
