/*
 * Values of the interface objects of SYSTEM B that the tests of the System B core send and expect.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */
#ifndef TEST_LIB_TEST_CASES_SYSTEMB_TEST_CONSTANTS_H_
#define TEST_LIB_TEST_CASES_SYSTEMB_TEST_CONSTANTS_H_

#include <cstdint>

// load state "Loading" of an interface object (KNX 03_05_01 v01.10.01 4.23.2.3.1 Table 92)
constexpr uint8_t LOAD_STATE_LOADING = 0x02;

// access octet of a property description: read level in the high nibble, write level in the low nibble (KNX 03_03_07
// v02.01.01 3.4.3.1); read only 3/x, writable 3/3 (06 Profiles v02.01.01 A.1.2.1 Table 3)
constexpr uint8_t ACCESS_RO = 0x30;
constexpr uint8_t ACCESS_RW = 0x33;
constexpr uint8_t WRITE_ENABLE = 0x80; //!< bit 7 of the type octet of the description (KNX 03_03_07 v02.01.01 3.4.3.1)

#endif /* TEST_LIB_TEST_CASES_SYSTEMB_TEST_CONSTANTS_H_ */
