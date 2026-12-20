/*
 *  timer.cpp - Timer manipulation and time functions.
 *
 *  Copyright (c) 2014 Stefan Taferner <stefan.taferner@gmx.at>
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */

#include <sblib/timer.h>
#include <sblib/interrupt.h>


#define SYSTICK_ENABLED             ((SysTick->CTRL &  SysTick_CTRL_ENABLE_Msk) == SysTick_CTRL_ENABLE_Msk)
#define SYSTICK_INTERRUPT_ENABLED   ((SysTick->CTRL &  SysTick_CTRL_TICKINT_Msk) == SysTick_CTRL_TICKINT_Msk)

// The number of milliseconds since processor start/reset
static volatile unsigned int systemTime = 0;

// The timers
static LPC_TMR_TypeDef* const timers[4] = { LPC_TMR16B0, LPC_TMR16B1, LPC_TMR32B0, LPC_TMR32B1 };

void delay(unsigned int msec)
{
#ifndef IAP_EMULATION
    // check that SysTick is enabled, this also reads and resets COUNTFLAG
    if ((!SYSTICK_ENABLED) && (!SYSTICK_INTERRUPT_ENABLED))
    {
        fatalError(); // no SysTick, no delay()
    }

    // if any interrupt is active, fall-back to delayMicroseconds() (waiting SysTick's)
    // otherwise "while" will end in an infinite loop
    if (isInsideInterrupt())
    {
        constexpr unsigned int maxDelayMs = MAX_DELAY_MILLISECONDS;
        while (msec > maxDelayMs)
        {
            delayMicroseconds(maxDelayMs * 1000);
            msec -= (maxDelayMs);
        }

        delayMicroseconds(msec * 1000);

        return;
    }
#endif

    unsigned int lastSystemTime = systemTime;
    while (msec)
    {
        if (lastSystemTime == systemTime)
        {
            __WFI();
        }
        else
        {
            lastSystemTime = systemTime;
            --msec;
        }
    }
}

void delayMicroseconds(const unsigned int usec)
{
#ifdef IAP_EMULATION
    // Host tests: the CPU emulation runs its wait hooks, the simulated time stays (test/sblib/cpu-emu)
    _test_delay_microseconds();
    return;
#endif
    uint16_t lastSystemTickValue = SysTick->VAL; // get our start SysTickcount
    int ticksToWait = 1; // as fast as we can go

    if (usec > MIN_DELAY_MICROSECONDS)
    {
        if (usec > MAX_DELAY_MICROSECONDS)
        {
            fatalError(); //stop execution otherwise we can run into an overflow
        };
        ticksToWait = (usec - MIN_DELAY_MICROSECONDS) * (SystemCoreClock / 1000000);
        // ticksToWait = ((usec - MIN_DELAY_MICROSECONDS) * (SystemCoreClock / 1000)) / 1000; // this is more precise but also slower
    }

    while (ticksToWait > 0)
    {
        // don't use SysTick->CTRL COUNTFLAG, by reading and processing it
        // an undetected overflow can happen
        const uint16_t sysTickValue = SysTick->VAL; // use word access for SysTick register
        int elapsed = lastSystemTickValue - sysTickValue;
        if (elapsed < 0)
        {
            elapsed += SysTick->LOAD;
        }
        ticksToWait -= elapsed;
        lastSystemTickValue = sysTickValue;
    }
}

#ifdef IAP_EMULATION
void setMillis(unsigned int newSystemTime)
{
    systemTime = newSystemTime;
}
#endif

unsigned int millis()
{
    return systemTime;
}

unsigned int elapsed(const unsigned int ref)
{
    return millis() - ref;
}

//----- Class Timer -----------------------------------------------------------

Timer timer16_0(TIMER16_0);
Timer timer16_1(TIMER16_1);
Timer timer32_0(TIMER32_0);
Timer timer32_1(TIMER32_1);


Timer::Timer(const uint8_t aTimerNum)
{
    timerNum = aTimerNum;
    timer = timers[aTimerNum];
}

void Timer::begin() const
{
    LPC_SYSCON->SYSAHBCLKCTRL |= 1 << (7 + timerNum);

    timer->EMR = 0;
    timer->MCR = 0;
    timer->CCR = 0;
}


void Timer::matchMode(const int channel, const int mode) const
{
    // Configure the match control channel
    const int offset = channel * 3;
    timer->MCR = (timer->MCR
               & ~(7 << offset))
               | ((mode & 7) << offset);

    // Configure the external match channel
    matchModePinConfig(channel, mode);
}

int Timer::matchMode(const int channel) const
{
    // Query the match control channel
    int offset = channel * 3;
    int mode = (timer->MCR >> offset) & 7;

    // Query the external match channel
    offset = channel << 1;
    mode |= (timer->EMR >> offset) & 0x30;

    return mode;
}

void Timer::captureMode(const int channel, const int mode) const
{
    const short offset = channel * 3;

    short val = (mode >> 6) & 3;
    if (mode & INTERRUPT)
        val |= 4;

    timer->CCR = (timer->CCR
               & ~(7 << offset))
               | (val << offset);
}

int Timer::captureMode(const int channel) const
{
    int mode = ((timer->CCR >> (channel * 3)) & 7) << 6;

    if (mode & 0x100)
    {
        mode &= 0xc0;
        mode |= INTERRUPT;
    }

    return mode;
}

void Timer::counterMode(const int mode, const int clearMode) const
{
    int config = 0;

    if (mode & RISING_EDGE)
        config |= 0x1;
    if (mode & FALLING_EDGE)
        config |= 0x2;
    if (mode & CAP1)
        config |= 0x4;

    if (clearMode)
    {
        config |= 0x10;

        if (clearMode & (CAP1 | FALLING_EDGE))
            config |= 0x60;
        else if (clearMode & (CAP1 | RISING_EDGE))
            config |= 0x40;
        else if (clearMode & (CAP0 | FALLING_EDGE))
            config |= 0x20;
        // CAP0 | RISING_EDGE is 0x00
    }

    timer->CTCR = config;
}

void Timer::setIRQPriority(const InterruptPriority newPriority) const
{
    if (this == &timer16_0)
    {
        setInterruptPriority(TIMER_16_0_IRQn, newPriority);
    }
    else if (this == &timer16_1)
    {
        setInterruptPriority(TIMER_16_1_IRQn, newPriority);
    }
    else if (this == &timer32_0)
    {
        setInterruptPriority(TIMER_32_0_IRQn, newPriority);
    }
    else if (this == &timer32_1)
    {
        setInterruptPriority(TIMER_32_1_IRQn, newPriority);
    }
}

//
// The original timer handler is used for performance reasons.
//
extern "C" void SysTick_Handler()
{
    ++systemTime;
}
