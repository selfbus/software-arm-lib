/**
 * C++ library hooks of the example for newlib-nano on the LPC11xx: small replacements for __aeabi_atexit and the
 * terminate handler of libstdc++.
 * Heap (_sbrk) and abort() are in lpc11xx/libc_stubs.cpp of the library; operator new and delete are those of
 * libstdc++, new calls abort() (fatalError()) if the heap is exhausted.
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

/**
 * @brief Does not register the destructors of static objects, main() never returns.
 * @return 0 (success).
 */
extern "C" int __aeabi_atexit(void* /* object */, void (* /* destructor */)(void*), void* /* dsoHandle */)
{
    return 0;
}

namespace __gnu_cxx
{
    /**
     * @brief Called for an uncaught C++ exception, stops in an endless loop.
     * @details Replaces the handler of libstdc++, which prints the demangled name of the exception and pulls in a
     *          lot of code.
     */
    void __verbose_terminate_handler()
    {
        while (true)
        {
        }
    }
} // namespace __gnu_cxx
