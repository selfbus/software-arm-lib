/*
 * Bus: end(), pause() and resume() before begin()
 *
 * Before begin() no bus interrupt runs, so a wait for one never ends: end() and pause() must return at once, resume()
 * must not start the bus. A wait shows as a test program that doesn't end.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include <sblib/eib/bus.h>
#include <sblib/eib/knx_lpdu.h>
#include <sblib/io_pin_names.h>
#include <sblib/timer.h>

#include <catch.hpp> // If possible, include catch.hpp as last header

namespace
{
    /** True if the capture of the bus input interrupts: the bus waits for a falling edge (Bus::initState()) */
    bool captureInterrupt()
    {
        return (timer16_1.captureMode(CAP0) & INTERRUPT) != 0;
    }
} // namespace

TEST_CASE("Bus::end() before Bus::begin() returns, begin() starts the bus", "[bus]")
{
    // The bus as BcuBase creates it (bcu_base.cpp), without address table and callback
    Bus bus(nullptr, timer16_1, PIN_EIB_RX, PIN_EIB_TX, CAP0, TIMER_MATCH_MAT0, nullptr);
    timer16_1.captureMode(CAP0, FALLING_EDGE); // no capture interrupt left by an earlier test

    bus.end();
    bus.pause(true);
    bus.resume();
    CHECK_FALSE(captureInterrupt());

    bus.begin(PHY_ADDR_DEFAULT);
    CHECK(captureInterrupt());
}
