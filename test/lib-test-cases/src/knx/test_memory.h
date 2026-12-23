/*
 * Test class for the memory.h
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#ifndef TEST_SBLIB_KNX_MEMORY_H_
#define TEST_SBLIB_KNX_MEMORY_H_

#include <sblib/eib/memory.h>


class TestMemory final : public Memory
{
public:
    TestMemory() = delete;
    TestMemory(const uint32_t start, const uint32_t size) :
        Memory(start, size) {}

    //using Memory::startAddr;
    //using Memory::endAddr;
    //using Memory::size;
    using Memory::normalizeAddress;
    //using Memory::inRange;

    // Implement dummy abstract methods,
    // [[maybe_unused]] is used to avoid warnings about unused parameters, as these methods are not actually tested.
    uint8_t& operator[]([[maybe_unused]] const uint32_t address) override { return dummyByte; }
    uint8_t& operator[]([[maybe_unused]] const uint32_t address) const override { return dummyByte; }

    [[nodiscard]] uint8_t getUInt8([[maybe_unused]] uint32_t address) const override { return 0;}
    [[nodiscard]] uint16_t getUInt16([[maybe_unused]] uint32_t address) const override { return 0;}

    uint32_t writeBlockCalls = 0;    //!< number of calls of writeBlock()
    uint32_t lastWriteAddress = 0;   //!< address of the last call of writeBlock()
    uint32_t lastWriteCount = 0;     //!< count of the last call of writeBlock()
    uint8_t lastWriteFirstByte = 0;  //!< first byte of the last call of writeBlock()

protected:
    // Records the call, so the tests see what Memory::write passes on
    [[nodiscard]] bool writeBlock(const uint32_t address, const uint8_t* src, const uint32_t count) override
    {
        writeBlockCalls++;
        lastWriteAddress = address;
        lastWriteCount = count;
        lastWriteFirstByte = src[0];
        return true;
    }

private:
    mutable uint8_t dummyByte = 0;
};

#endif /* TEST_SBLIB_KNX_MEMORY_H_ */
