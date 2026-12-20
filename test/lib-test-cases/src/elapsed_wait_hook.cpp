/*
 * Host tests: every elapsed() of the code under test is a wait and runs the wait hooks
 *
 * CMakeLists.txt links the tests with --wrap for elapsed(). The peripheral models and the simulated time then advance
 * in the waiting thread, see test/sblib/cpu-emu/wait_hook.h. The firmware is not affected, the wrapper exists only in
 * this test build.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "wait_hook.h"

/** The original elapsed() (mangled name _Z7elapsedj) of sblib/src/timer.cpp. */
extern "C" unsigned int __real__Z7elapsedj(unsigned int ref);

/** Replaces the calls of elapsed(), see --wrap in CMakeLists.txt. */
extern "C" unsigned int __wrap__Z7elapsedj(const unsigned int ref)
{
    runWaitHooks();
    return __real__Z7elapsedj(ref);
}
