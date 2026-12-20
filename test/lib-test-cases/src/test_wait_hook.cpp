/*
 *  Unit tests for the wait hooks of the host tests (test/sblib/cpu-emu/wait_hook.h): WaitHook and runWaitHooks()
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */

#include "wait_hook.h"
#include <vector>

#include <catch.hpp>

TEST_CASE("Wait hooks run in the order they were installed", "[wait_hook]")
{
    std::vector<int> calls;
    bool secondSawFirstActed = false;
    WaitHook first([&calls](bool)
    {
        calls.push_back(1);
        return true;
    });
    WaitHook second([&calls, &secondSawFirstActed](const bool actedBefore)
    {
        calls.push_back(2);
        secondSawFirstActed = actedBefore;
        return false;
    });

    REQUIRE(runWaitHooks());
    REQUIRE(calls == std::vector<int> {1, 2});
    REQUIRE(secondSawFirstActed);
}

TEST_CASE("A removed wait hook no longer runs", "[wait_hook]")
{
    std::vector<int> calls;
    WaitHook kept([&calls](bool)
    {
        calls.push_back(1);
        return false;
    });
    {
        WaitHook removed([&calls](bool)
        {
            calls.push_back(2);
            return true;
        });
    }

    REQUIRE_FALSE(runWaitHooks());
    REQUIRE(calls == std::vector<int> {1});
}
