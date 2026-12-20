/**
 * Hooks that run in every wait of the code under test, in the waiting thread
 *
 * The code under test waits in loops that end when a peripheral changes its registers or when millis() reaches a
 * time limit, for example Stream::timedRead() (elapsed()), delay() (__WFI()) and delayMicroseconds(). If the
 * peripheral models and the simulated time ran in threads of their own on the host, the waiting thread would spin and
 * the result and the duration of a test would depend on how often these threads get the CPU.
 *
 * Instead, each wait calls runWaitHooks(): elapsed() through the linker option --wrap=_Z7elapsedj (see
 * test/lib-test-cases/CMakeLists.txt), __WFI() through _test_wfi() and delayMicroseconds() through
 * _test_delay_microseconds() (core_cmInstr.h). The hooks run in the order they were installed: first the peripheral
 * models (they answer the code under test), then the simulated time.
 *
 * The test program has to be linked with --wrap=_Z7elapsedj and elapsed_wait_hook.cpp, as in
 * test/lib-test-cases/CMakeLists.txt. Without it the hooks run only in delay() and delayMicroseconds(), and a loop on
 * elapsed() never ends.
 *
 * Every call of elapsed() runs the hooks, also one that only measures a time (BcuDefault::loop(), a duration in a
 * test). A test therefore measures a duration with millis() - start, not with elapsed(start).
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef SBLIB_TEST_CPU_EMU_WAIT_HOOK_H_
#define SBLIB_TEST_CPU_EMU_WAIT_HOOK_H_

#include <functional>

/**
 * @brief One hook, installed for the lifetime of the object.
 *
 * The hooks run in the order they were installed. The function gets whether a hook that ran before it in this wait
 * returned true, and returns whether it acted itself. A peripheral model returns true if it changed a register; a
 * simulated time can read the parameter and stand still while the model answers. SystemTimeSimulator ignores it.
 */
class WaitHook
{
public:
    using Function = std::function<bool(bool actedBefore)>;

    explicit WaitHook(Function function);
    ~WaitHook();

    WaitHook(const WaitHook&) = delete;
    WaitHook& operator=(const WaitHook&) = delete;

private:
    Function hook;
};

/**
 * @brief Run all installed hooks once.
 * @return true if one of them acted.
 */
bool runWaitHooks();

#endif /* SBLIB_TEST_CPU_EMU_WAIT_HOOK_H_ */
