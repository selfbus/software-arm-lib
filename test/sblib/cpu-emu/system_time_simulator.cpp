/*
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */

#include "system_time_simulator.h"
#include <sblib/timer.h>

SystemTimeSimulator::SystemTimeSimulator(const uint32_t initIncrement)
        : increment(initIncrement)
{
}

SystemTimeSimulator::~SystemTimeSimulator()
{
    stop();
}

void SystemTimeSimulator::start()
{
    if (hook)
    {
        return;
    }

    hook = std::make_unique<WaitHook>(
            [this](bool)
            {
                setMillis(millis() + increment);
                return false;
            });
}

void SystemTimeSimulator::stop()
{
    hook.reset();
}

bool SystemTimeSimulator::isRunning() const
{
    return hook != nullptr;
}

void SystemTimeSimulator::setIncrement(const uint32_t newIncrement)
{
    increment = newIncrement;
}
