/*
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */
#ifndef SB_LIB_SYSTEM_TIME_SIMULATOR_H_
#define SB_LIB_SYSTEM_TIME_SIMULATOR_H_

#include <cstdint>
#include <memory>
#include "wait_hook.h"

/**
 *  Simulates systemTime incrementing for unit tests: while started, every wait of the code under test (elapsed(),
 *  delay() through __WFI()) advances systemTime by the increment, in the waiting thread (see wait_hook.h). A time
 *  limit of n milliseconds so ends after about n waits, independent of the real time and of the load of the computer.
 *
 *  The test program has to be linked with --wrap=_Z7elapsedj (test/lib-test-cases/CMakeLists.txt), otherwise the
 *  time advances only in delay(). Every elapsed() is a wait, also one that only measures a time: measure durations in
 *  a test with millis() - start.
 *
 *  Usage:
 *  @code
 *      SystemTimeSimulator sim;  // one millisecond per wait
 *      sim.start();
 *      // ... code under test that uses millis() / delay() ...
 *      sim.stop();
 *  @endcode
 *
 *  @note Requires @ref IAP_EMULATION to be defined (for setMillis()).
 */
class SystemTimeSimulator
{
public:
    /**
     * Constructor for SystemTimeSimulator.
     *
     * @param initIncrement How much to add to systemTime in each wait (default 1).
     */
    explicit SystemTimeSimulator(uint32_t initIncrement = 1);

    ~SystemTimeSimulator();

    SystemTimeSimulator(const SystemTimeSimulator&) = delete;
    SystemTimeSimulator& operator=(const SystemTimeSimulator&) = delete;

    /// Start advancing the time in the waits.
    void start();

    /// Stop advancing the time.
    void stop();

    /// Check whether the simulator is running.
    bool isRunning() const;

    /// Change the increment value while running.
    void setIncrement(uint32_t newIncrement);

private:
    uint32_t increment;
    std::unique_ptr<WaitHook> hook;
};

#endif /* SB_LIB_SYSTEM_TIME_SIMULATOR_H_ */
