/**
 * Minimal C library hooks for newlib-nano on the LPC11xx: heap (_sbrk) and abort() (fatalError())
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "sblib/utils.h"
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

extern "C" {
extern uint8_t __HeapBase;   //!< Start of the heap, end of .noinit (linker script)
extern uint8_t __StackLimit; //!< Lower end of the stack reserve, __StackTop - __StackSize (linker script)

void* _sbrk(ptrdiff_t increment);
}

namespace
{
    uint8_t* heapEnd = &__HeapBase; //!< Current end of the heap
}

/**
 * @brief Extends the heap for malloc().
 * @details The heap grows up to the stack reserve below __StackTop (__StackLimit, size in the linker script).
 * @param increment Number of bytes to add.
 * @return Previous end of the heap, or (void*) -1 with errno = ENOMEM if the heap would reach the stack reserve.
 */
void* _sbrk(const ptrdiff_t increment)
{
    uint8_t* const previousEnd = heapEnd;
    if (previousEnd + increment > &__StackLimit)
    {
        errno = ENOMEM;
        return reinterpret_cast<void*>(-1);
    }
    heapEnd = previousEnd + increment;
    return previousEnd;
}

/**
 * @brief Stops with fatalError(): pins in secure modes, the fatal error LED blinks.
 * @details Used by operator new if the heap is exhausted.
 */
[[noreturn]] void abort()
{
    fatalError();
    while (true) // fatalError() does not return, but it is not declared [[noreturn]]
    {
    }
}
