/*
 * Test class for the userEeprom.h
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef TEST_SBLIB_KNX_USEREEPROM_H_
#define TEST_SBLIB_KNX_USEREEPROM_H_

#include <sblib/eib/userEepromBCU1.h>

/**
 * The user EEPROM of a BCU1 with any start and size.
 * @details The fields and setters are those of @ref UserEepromBCU1.
 */
class TestUserEeprom final : public UserEepromBCU1
{
public:
    TestUserEeprom() = delete;

    TestUserEeprom(const uint32_t start, const uint32_t size, const uint32_t flashSize) :
        UserEepromBCU1(start, size, flashSize) {}

    using UserEeprom::findValidPage;
};


#endif /* TEST_SBLIB_KNX_USEREEPROM_H_ */
