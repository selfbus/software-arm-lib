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
#include <cstdint>
#include <vector>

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


/**
 * @return All bytes of @p memory, read through its public getUInt8().
 */
inline std::vector<uint8_t> memoryContent(const Memory& memory)
{
    std::vector<uint8_t> bytes;
    for (uint32_t address = memory.startAddr(); address <= memory.endAddr(); address++)
    {
        bytes.push_back(memory.getUInt8(address));
    }
    return bytes;
}

/**
 * @return The addresses at which @p memory differs from @p before, a result of @ref memoryContent().
 */
inline std::vector<uint32_t> changedAddresses(const Memory& memory, const std::vector<uint8_t>& before)
{
    const std::vector<uint8_t> after = memoryContent(memory);
    std::vector<uint32_t> addresses;
    for (uint32_t index = 0; index < after.size(); index++)
    {
        if (after[index] != before[index])
        {
            addresses.push_back(memory.startAddr() + index);
        }
    }
    return addresses;
}

#endif /* TEST_SBLIB_KNX_USEREEPROM_H_ */
