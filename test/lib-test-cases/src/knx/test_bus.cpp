/*
 * Unit tests of Bus::stopImmediately()
 *
 * A bus voltage failure stops the bus from the ADC interrupt. The stop must leave the bus timer without a source of
 * its interrupt, and only begin() may start the bus again: pause() of an interrupted flush doesn't wait for a
 * pausable state, its resume() doesn't start the bus.
 *
 * The timer and the NVIC are plain memory in the host build (cpu-emu/system_lpc11xx.cpp), no interrupt comes. The
 * test reads the configuration of the bus timer through the public Timer interface.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include <sblib/eib/bus.h>
#include <sblib/eib/bus_const.h>
#include <sblib/eib/knx_lpdu.h>
#include <sblib/io_pin_names.h>
#include <sblib/platform.h>
#include <sblib/timer.h>

#include <cstdint>
#include <cstring>

#include <catch.hpp> // If possible, include catch.hpp as last header

extern unsigned int wfiSystemTimeInc; // cpu-emu/system_lpc11xx.cpp: each WFI advances millis() by this

namespace
{
    /** Channels of the bus timer timer16_1 as the BCU uses them (bcu_base.cpp, constructor of BcuBase) */
    constexpr TimerCapture BUS_CAPTURE_CHANNEL = CAP0;
    constexpr TimerMatch BUS_PWM_CHANNEL = TIMER_MATCH_MAT0;

    /** Match channels of a timer: TIMER_MATCH_MAT0 to TIMER_MATCH_MAT3 (timer.h, Timer::matchMode()) */
    constexpr int MATCH_CHANNEL_COUNT = 4;

    /** PWM match the 16 bit counter never reaches, so no pulse starts on the TX pin */
    constexpr unsigned int PWM_MATCH_NO_PULSE = UINT16_MAX;

    /** PWM match of a 0 bit being sent: its pulse starts after the high part of the bit (bus_const.h, BIT_WAIT_TIME) */
    constexpr unsigned int PWM_MATCH_PULSE_RUNNING = BIT_WAIT_TIME;

    /** NVIC bit of timer16_1 in ISER, ICER and ICPR: bit IRQn (CMSIS core_cm0.h, NVIC_EnableIRQ() and the following) */
    constexpr uint32_t BUS_TIMER_IRQ = 1u << TIMER_16_1_IRQn;

    /** Bus::pause() executes one WFI after it paused the bus, also when the bus is pausable at once */
    constexpr unsigned int WFI_AFTER_PAUSING = 1;

    /** True if the bus timer has a source of its interrupt: the capture of the RX pin or any match channel */
    bool busTimerInterruptSource()
    {
        if ((timer16_1.captureMode(BUS_CAPTURE_CHANNEL) & INTERRUPT) != 0)
        {
            return true;
        }
        for (int channel = 0; channel < MATCH_CHANNEL_COUNT; ++channel)
        {
            if ((timer16_1.matchMode(channel) & INTERRUPT) != 0)
            {
                return true;
            }
        }
        return false;
    }

    /** True if a match channel resets the counter before it reaches the PWM match, so no pulse starts */
    bool counterResetsBeforePwmMatch()
    {
        const unsigned int pwmMatch = timer16_1.match(BUS_PWM_CHANNEL);
        for (int channel = 0; channel < MATCH_CHANNEL_COUNT; ++channel)
        {
            const bool resets = (timer16_1.matchMode(channel) & RESET) != 0;
            if ((channel != BUS_PWM_CHANNEL) && resets && (timer16_1.match(channel) < pwmMatch))
            {
                return true;
            }
        }
        return false;
    }

    /** A bus on timer16_1 like the one of the BCU, started with begin() */
    struct StartedBus
    {
        StartedBus()
        {
            memset(LPC_TMR16B1, 0, sizeof(*LPC_TMR16B1)); // Bus::begin() waits for a low PWM output (EMR)
            memset(NVIC, 0, sizeof(*NVIC));
            bus.begin(PHY_ADDR_DEFAULT);
        }

        Bus bus{nullptr, timer16_1, PIN_EIB_RX, PIN_EIB_TX, BUS_CAPTURE_CHANNEL, BUS_PWM_CHANNEL, nullptr};
    };
} // namespace

TEST_CASE("Bus::stopImmediately() stops the bus until begin()", "[bus][stop]")
{
    StartedBus started;
    Bus& bus = started.bus;
    REQUIRE(busTimerInterruptSource());
    REQUIRE((NVIC->ISER[0] & BUS_TIMER_IRQ) != 0);
    REQUIRE_FALSE(counterResetsBeforePwmMatch());

    // A 0 bit is being sent: its pulse comes with the PWM match
    timer16_1.match(BUS_PWM_CHANNEL, PWM_MATCH_PULSE_RUNNING);

    memset(NVIC, 0, sizeof(*NVIC));
    bus.stopImmediately();

    // The bus timer has neither a capture nor a match interrupt, its interrupt is disabled and no longer pending
    CHECK_FALSE(busTimerInterruptSource());
    CHECK((NVIC->ICER[0] & BUS_TIMER_IRQ) != 0);
    CHECK((NVIC->ICPR[0] & BUS_TIMER_IRQ) != 0);
    CHECK(timer16_1.match(BUS_PWM_CHANNEL) == PWM_MATCH_NO_PULSE);
    CHECK(counterResetsBeforePwmMatch());

    SECTION("pause() doesn't wait for a pausable state")
    {
        wfiSystemTimeInc = 1;
        const unsigned int start = millis();
        bus.pause(true);
        const unsigned int waits = millis() - start;
        wfiSystemTimeInc = 0;
        CHECK(waits == WFI_AFTER_PAUSING);
        CHECK_FALSE(busTimerInterruptSource());
    }

    SECTION("resume() doesn't start the bus")
    {
        bus.resume();
        CHECK_FALSE(busTimerInterruptSource());
    }

    SECTION("begin() starts the bus again, a later resume() too")
    {
        bus.begin(PHY_ADDR_DEFAULT);
        CHECK(busTimerInterruptSource());
        CHECK((NVIC->ISER[0] & BUS_TIMER_IRQ) != 0);

        // The capture without interrupt as pause() leaves it, resume() restarts the capture of the RX pin
        timer16_1.captureMode(BUS_CAPTURE_CHANNEL, FALLING_EDGE);
        bus.resume();
        CHECK((timer16_1.captureMode(BUS_CAPTURE_CHANNEL) & INTERRUPT) != 0);
    }
}
