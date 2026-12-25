/*
 * Tests for SystemBStore, the non-volatile memory of a System B device, with a RAM mirror and a fake persist.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */
#include "systemb_test_constants.h"
#include <sblib/eib/systemb/layout.h>
#include <sblib/eib/systemb/persist.h>
#include <sblib/eib/systemb/store.h>
#include <cstdint>
#include <cstring>
#include <catch.hpp>

namespace
{
    // A layout of the test, the store takes any layout (layout.h): 256 octets from 1000h, the head in front of the
    // allocation range 1080h..10FFh. The MCB field holds 1, 1, 1, 3 and 1 elements of 8 octets (KNX 03_05_01 Table 12),
    // so it ends at 20h + 7 * 8 = 58h; 5 segment sizes of 4 octets end at 6Ch, 5 error codes at 71h, 3 keys of 4 octets
    // (03_03_07 3.5.8) from 74h end at 80h.
    constexpr uint32_t START = 0x1000;
    constexpr uint32_t SIZE = 0x100;
    constexpr uint32_t ALLOCATION_START = 0x1080;
    constexpr uint32_t ALLOCATION_END = 0x1100;
    constexpr uint32_t LOAD_STATE_OFFSET = 0x00;
    constexpr uint32_t LOAD_STATE_COUNT = 6;
    constexpr uint32_t TABLE_ADDR_OFFSET_0 = 0x08;
    constexpr uint32_t MCB_FIELD_OFFSET = 0x20;
    constexpr uint32_t MCB_FIELD_END_OFFSET = 0x58;
    constexpr uint32_t ALLOCATION_SIZE_OFFSET = 0x58;
    constexpr uint32_t ERROR_CODE_OFFSET = 0x6C;
    constexpr uint32_t KEY_TABLE_OFFSET = 0x74;
    constexpr uint32_t KEY_LEVELS = 3;
    constexpr uint32_t TABLE_COUNT = SystemBLayout::TABLE_COUNT;
    constexpr uint32_t APPLICATION_1 = 3;       //!< the table with 3 MCB elements
    constexpr uint32_t MCB_ELEMENT_SIZE = 8;    //!< KNX 03_05_01 Table 12
    constexpr uint32_t MCB_CRC_POSITION = 6;    //!< octet of the CRC in an MCB element, Table 12
    constexpr uint32_t MCB_ACCESS_POSITION = 5; //!< octet of the access byte in an MCB element, Table 12
    constexpr uint32_t KEY_NONE = 0xFFFFFFFF;   //!< no key, KNX 03_03_07 3.5.8
    constexpr uint32_t KEY_LENGTH = 4;          //!< octets of a key, KNX 03_03_07 3.5.8
    /// octets of a segment size, like the segment size of an MCB element (KNX 03_05_01 Table 12)
    constexpr uint32_t SEGMENT_SIZE_LENGTH = 4;

    constexpr SystemBLayout LAYOUT = {START,
                                      SIZE,
                                      ALLOCATION_START,
                                      ALLOCATION_END,
                                      LOAD_STATE_OFFSET,
                                      LOAD_STATE_COUNT,
                                      {TABLE_ADDR_OFFSET_0, 0x0A, 0x0C, 0x0E, 0x10},
                                      MCB_FIELD_OFFSET,
                                      {1, 1, 1, 3, 1},
                                      ALLOCATION_SIZE_OFFSET,
                                      ERROR_CODE_OFFSET,
                                      KEY_TABLE_OFFSET,
                                      KEY_LEVELS};

    static_assert(LAYOUT.mcbFieldEndOffset() == MCB_FIELD_END_OFFSET, "the MCB field of the test ends at 58h");

    /** Persist of the test: copies the writes into the mirror, counts the calls and can fail */
    class FakePersist final : public SystemBPersist
    {
    public:
        bool load(uint8_t* mirror, const uint32_t size) override
        {
            loads++;
            memset(mirror, loadedValue, size);
            return true;
        }

        bool write(uint8_t* mirror, const uint32_t offset, const uint8_t* src, const uint32_t count) override
        {
            writes++;
            if (rejectWrites)
            {
                return false;
            }
            memcpy(mirror + offset, src, count);
            return true;
        }

        bool save(const uint8_t* /* mirror */, const uint32_t /* size */) override
        {
            saves++;
            return !failSave;
        }

        uint8_t loadedValue = 0;
        bool rejectWrites = false;
        bool failSave = false;
        int loads = 0;
        int writes = 0;
        int saves = 0;
    };

    /**
     * Persist of the test over a memory with its own modified flag, like a user EEPROM: the writes of the store and
     * the direct writes (writeDirect()) mark it, save() unmarks it. Counts the saves.
     */
    class MemoryPersist final : public SystemBPersist
    {
    public:
        bool load(uint8_t* /* mirror */, const uint32_t /* size */) override { return true; }

        bool write(uint8_t* mirror, const uint32_t offset, const uint8_t* src, const uint32_t count) override
        {
            memcpy(mirror + offset, src, count);
            memoryModified = true;
            return true;
        }

        bool save(const uint8_t* /* mirror */, const uint32_t /* size */) override
        {
            saves++;
            memoryModified = false;
            return true;
        }

        [[nodiscard]] bool modified(const bool /* storeChanged */) const override { return memoryModified; }

        /// A write of the memory without the store
        void writeDirect(uint8_t* mirror, const uint32_t offset, const uint8_t value)
        {
            mirror[offset] = value;
            memoryModified = true;
        }

        bool memoryModified = false;
        int saves = 0;
    };

    /** A store of LAYOUT with a mirror filled with 00h, like a new device */
    struct StoreFixture
    {
        uint8_t mirror[SIZE] = {};
        FakePersist persist;
        SystemBStore store{LAYOUT, mirror, &persist};
    };
} // namespace

TEST_CASE("SystemBStore sets and reads the load states", "[systemb][store]")
{
    StoreFixture f;

    REQUIRE(f.store.setLoadState(LOAD_STATE_COUNT - 1, LOAD_STATE_LOADING));

    CHECK(f.store.loadState(LOAD_STATE_COUNT - 1) == LOAD_STATE_LOADING);
    CHECK(f.mirror[LOAD_STATE_OFFSET + LOAD_STATE_COUNT - 1] == LOAD_STATE_LOADING);
    CHECK(f.store.loadState(0) == 0);
    CHECK_FALSE(f.store.setLoadState(LOAD_STATE_COUNT, LOAD_STATE_LOADING));
    CHECK(f.store.loadState(LOAD_STATE_COUNT) == 0);
}

TEST_CASE("SystemBStore keeps the table addresses low octet first", "[systemb][store]")
{
    StoreFixture f;

    REQUIRE(f.store.setTableAddr(0, 0x10A2));

    CHECK(f.store.tableAddr(0) == 0x10A2);
    uint8_t bytes[2] = {};
    REQUIRE(f.store.read(START + TABLE_ADDR_OFFSET_0, bytes, sizeof(bytes)));
    CHECK(bytes[0] == 0xA2);
    CHECK(bytes[1] == 0x10);
    CHECK_FALSE(f.store.setTableAddr(TABLE_COUNT, 0x10A2));
    CHECK(f.store.tableAddr(TABLE_COUNT) == 0);
}

TEST_CASE("SystemBStore keeps the segment sizes big endian", "[systemb][store]")
{
    StoreFixture f;

    REQUIRE(f.store.setAllocationSize(TABLE_COUNT - 1, 0x01020304));

    CHECK(f.store.allocationSize(TABLE_COUNT - 1) == 0x01020304);
    const uint32_t sizeOffset = ALLOCATION_SIZE_OFFSET + (TABLE_COUNT - 1) * SEGMENT_SIZE_LENGTH;
    CHECK(f.mirror[sizeOffset] == 0x01);
    CHECK(f.mirror[sizeOffset + 3] == 0x04);
    CHECK(f.store.allocationSize(0) == 0);
    CHECK_FALSE(f.store.setAllocationSize(TABLE_COUNT, 1));
    CHECK(f.store.allocationSize(TABLE_COUNT) == 0);
}

TEST_CASE("SystemBStore finds the lowest free address in the allocation range", "[systemb][store]")
{
    constexpr uint32_t ALLOCATION_RANGE = ALLOCATION_END - ALLOCATION_START;
    constexpr uint32_t SEGMENT_SIZE = 0x20;
    constexpr uint32_t NO_TABLE = TABLE_COUNT;
    StoreFixture f;

    SECTION("an empty range starts at its start")
    {
        CHECK(f.store.lowestFreeAddress(0, SEGMENT_SIZE) == ALLOCATION_START);
        CHECK(f.store.lowestFreeAddress(0, ALLOCATION_RANGE) == ALLOCATION_START);
        CHECK(f.store.allocatedEnd(NO_TABLE) == ALLOCATION_START);
    }

    SECTION("a gap between two segments is found")
    {
        // table 0 at the start, table 1 two segment sizes behind it: the gap holds one segment
        REQUIRE(f.store.setTableAddr(0, ALLOCATION_START));
        REQUIRE(f.store.setAllocationSize(0, SEGMENT_SIZE));
        REQUIRE(f.store.setTableAddr(1, ALLOCATION_START + 2 * SEGMENT_SIZE));
        REQUIRE(f.store.setAllocationSize(1, SEGMENT_SIZE));

        CHECK(f.store.lowestFreeAddress(2, SEGMENT_SIZE) == ALLOCATION_START + SEGMENT_SIZE);
        CHECK(f.store.lowestFreeAddress(2, SEGMENT_SIZE + 1) == ALLOCATION_START + 3 * SEGMENT_SIZE);
        CHECK(f.store.nextSegmentStart(ALLOCATION_START + 1, NO_TABLE) == ALLOCATION_START + 2 * SEGMENT_SIZE);
        CHECK(f.store.allocatedEnd(NO_TABLE) == ALLOCATION_START + 3 * SEGMENT_SIZE);
        CHECK(f.store.allocatedEnd(1) == ALLOCATION_START + SEGMENT_SIZE);
    }

    SECTION("the own segment of the table is free")
    {
        REQUIRE(f.store.setTableAddr(0, ALLOCATION_START));
        REQUIRE(f.store.setAllocationSize(0, SEGMENT_SIZE));

        CHECK(f.store.lowestFreeAddress(0, SEGMENT_SIZE) == ALLOCATION_START);
        CHECK(f.store.lowestFreeAddress(1, SEGMENT_SIZE) == ALLOCATION_START + SEGMENT_SIZE);
    }

    SECTION("a full range has no free address inside it")
    {
        REQUIRE(f.store.setTableAddr(0, ALLOCATION_START));
        REQUIRE(f.store.setAllocationSize(0, ALLOCATION_RANGE));

        CHECK(f.store.lowestFreeAddress(1, 1) == ALLOCATION_END);
        CHECK(f.store.lowestFreeAddress(0, ALLOCATION_RANGE) == ALLOCATION_START);
    }
}

TEST_CASE("SystemBStore reads and writes up to the limits of the memory", "[systemb][store]")
{
    constexpr uint32_t LAST = START + SIZE - 1;
    constexpr uint8_t VALUE = 0x5A;
    StoreFixture f;
    uint8_t octet = 0;

    CHECK(f.store.write(START, &VALUE, 1));
    CHECK(f.store.write(LAST, &VALUE, 1));
    CHECK(f.store.read(LAST, &octet, 1));
    CHECK(octet == VALUE);
    CHECK(f.mirror[0] == VALUE);

    CHECK_FALSE(f.store.write(START - 1, &VALUE, 1));
    CHECK_FALSE(f.store.write(LAST, &VALUE, 2));
    CHECK_FALSE(f.store.write(START + SIZE, &VALUE, 1));
    CHECK_FALSE(f.store.read(START - 1, &octet, 1));
    CHECK_FALSE(f.store.read(LAST, &octet, 2));
    CHECK_FALSE(f.store.fill(START, SIZE + 1, VALUE));
    CHECK(f.persist.writes == 2);
}

TEST_CASE("SystemBStore fills a range", "[systemb][store]")
{
    constexpr uint32_t FILL_START = ALLOCATION_START + 1;
    constexpr uint32_t FILL_COUNT = 40; // more than one piece of fill()
    constexpr uint8_t VALUE = 0xA5;
    StoreFixture f;

    REQUIRE(f.store.fill(FILL_START, FILL_COUNT, VALUE));

    const uint32_t first = FILL_START - START;
    CHECK(f.mirror[first - 1] == 0);
    CHECK(f.mirror[first] == VALUE);
    CHECK(f.mirror[first + FILL_COUNT - 1] == VALUE);
    CHECK(f.mirror[first + FILL_COUNT] == 0);
}

TEST_CASE("SystemBStore keeps the elements of the MCBs", "[systemb][store]")
{
    StoreFixture f;
    const uint32_t lastElement = f.store.mcbElements(APPLICATION_1);
    const uint32_t lastElementAddress = START + MCB_FIELD_OFFSET + (APPLICATION_1 + lastElement - 1) * MCB_ELEMENT_SIZE;

    REQUIRE(lastElement == 3);
    CHECK(f.store.mcbElementAddress(0, 1) == START + MCB_FIELD_OFFSET);
    CHECK(f.store.mcbElementAddress(APPLICATION_1, lastElement) == lastElementAddress);
    CHECK(f.store.mcbElementAddress(APPLICATION_1, lastElement + 1) == 0);
    CHECK(f.store.mcbElementAddress(APPLICATION_1, 0) == 0);
    CHECK(f.store.mcbElementAddress(TABLE_COUNT, 1) == 0);

    REQUIRE(f.store.setMcbSize(APPLICATION_1, 0x00012345, lastElement));
    REQUIRE(f.store.setMcbCrc(APPLICATION_1, 0xBEEF, lastElement));
    REQUIRE(f.store.setMcbAccess(APPLICATION_1, 0x33, lastElement));
    CHECK(f.store.mcbSize(APPLICATION_1, lastElement) == 0x00012345);
    CHECK(f.store.mcbCrc(APPLICATION_1, lastElement) == 0xBEEF);
    CHECK(f.store.mcbAccess(APPLICATION_1, lastElement) == 0x33);
    CHECK(f.store.mcbCrcControl(APPLICATION_1, lastElement) == 0);
    CHECK(f.mirror[lastElementAddress - START + MCB_CRC_POSITION] == 0xBE);
    CHECK(f.mirror[lastElementAddress - START + MCB_ACCESS_POSITION] == 0x33);
    CHECK_FALSE(f.store.setMcbSize(APPLICATION_1, 1, lastElement + 1));

    REQUIRE(f.store.clearMcb(APPLICATION_1));
    CHECK(f.store.mcbSize(APPLICATION_1, lastElement) == 0);
    CHECK(f.store.mcbCrc(APPLICATION_1, lastElement) == 0);
    CHECK_FALSE(f.store.clearMcb(TABLE_COUNT));
}

TEST_CASE("SystemBStore writes an error code only if it changes", "[systemb][store]")
{
    constexpr uint8_t ERROR_CODE = 6; // any code other than 0, no error (DPT_ErrorClass_System 20.011)
    StoreFixture f;

    REQUIRE(f.store.setErrorCode(TABLE_COUNT - 1, ERROR_CODE));
    REQUIRE(f.store.setErrorCode(TABLE_COUNT - 1, ERROR_CODE));

    CHECK(f.store.errorCode(TABLE_COUNT - 1) == ERROR_CODE);
    CHECK(f.mirror[ERROR_CODE_OFFSET + TABLE_COUNT - 1] == ERROR_CODE);
    CHECK(f.persist.writes == 1);
    CHECK_FALSE(f.store.setErrorCode(TABLE_COUNT, ERROR_CODE));
    CHECK(f.store.errorCode(TABLE_COUNT) == 0);
}

TEST_CASE("SystemBStore keeps the keys inverted, a new memory has no key", "[systemb][store]")
{
    constexpr uint32_t KEY = 0x11223344;
    StoreFixture f;

    CHECK(f.store.accessKey(0) == KEY_NONE);
    REQUIRE(f.store.setAccessKey(KEY_LEVELS - 1, KEY));

    CHECK(f.store.accessKey(KEY_LEVELS - 1) == KEY);
    const uint32_t keyOffset = KEY_TABLE_OFFSET + (KEY_LEVELS - 1) * KEY_LENGTH;
    CHECK(f.mirror[keyOffset] == static_cast<uint8_t>(~0x11));
    CHECK(f.mirror[keyOffset + 3] == static_cast<uint8_t>(~0x44));
    CHECK(f.store.accessKey(KEY_LEVELS) == KEY_NONE);
    CHECK_FALSE(f.store.setAccessKey(KEY_LEVELS, KEY));

    REQUIRE(f.store.setAccessKey(KEY_LEVELS - 1, KEY_NONE));
    CHECK(f.mirror[keyOffset] == 0);
}

TEST_CASE("SystemBStore saves the mirror only when modified", "[systemb][store]")
{
    constexpr uint8_t VALUE = 0x42;
    StoreFixture f;

    CHECK_FALSE(f.store.modified());
    CHECK(f.store.flush());
    CHECK(f.persist.saves == 0);

    SECTION("an unchanged octet does not modify the mirror")
    {
        constexpr uint8_t UNCHANGED = 0;
        REQUIRE(f.store.write(ALLOCATION_START, &UNCHANGED, 1));
        CHECK_FALSE(f.store.modified());
        CHECK(f.persist.writes == 1);
    }

    SECTION("a change is saved once")
    {
        REQUIRE(f.store.write(ALLOCATION_START, &VALUE, 1));
        CHECK(f.store.modified());

        CHECK(f.store.flush());
        CHECK_FALSE(f.store.modified());
        CHECK(f.store.flush());
        CHECK(f.persist.saves == 1);
    }

    SECTION("a failed save keeps the mirror modified")
    {
        REQUIRE(f.store.write(ALLOCATION_START, &VALUE, 1));
        f.persist.failSave = true;

        CHECK_FALSE(f.store.flush());
        CHECK(f.store.modified());

        f.persist.failSave = false;
        CHECK(f.store.flush());
        CHECK_FALSE(f.store.modified());
        CHECK(f.persist.saves == 2);
    }

    SECTION("a rejected write changes nothing")
    {
        f.persist.rejectWrites = true;
        CHECK_FALSE(f.store.write(ALLOCATION_START, &VALUE, 1));
        CHECK_FALSE(f.store.modified());
        CHECK(f.mirror[ALLOCATION_START - START] == 0);
    }
}

TEST_CASE("SystemBStore loads the mirror through the persist", "[systemb][store]")
{
    constexpr uint8_t SAVED_VALUE = 0x77;
    StoreFixture f;
    f.persist.loadedValue = SAVED_VALUE;
    REQUIRE(f.store.write(ALLOCATION_START, &SAVED_VALUE, 1));

    REQUIRE(f.store.load());

    CHECK(f.persist.loads == 1);
    CHECK(f.mirror[0] == SAVED_VALUE);
    CHECK(f.mirror[SIZE - 1] == SAVED_VALUE);
    CHECK_FALSE(f.store.modified());
}

// A persist that sees writes outside of the store: a change is saved once, whether the store or the memory itself
// wrote it
TEST_CASE("SystemBStore saves a write of the store and a direct write of the memory once", "[systemb][store]")
{
    constexpr uint8_t VALUE = 0x42;
    constexpr uint32_t DIRECT_OFFSET = ALLOCATION_START - START + 1; //!< an octet the memory writes without the store
    uint8_t mirror[SIZE] = {};
    MemoryPersist persist;
    SystemBStore store{LAYOUT, mirror, &persist};

    SECTION("a write of the store, then a direct one")
    {
        REQUIRE(store.write(ALLOCATION_START, &VALUE, 1));
        persist.writeDirect(mirror, DIRECT_OFFSET, VALUE);
    }

    SECTION("a direct write alone")
    {
        persist.writeDirect(mirror, DIRECT_OFFSET, VALUE);
    }

    CHECK(store.modified());
    CHECK(store.flush());
    CHECK_FALSE(store.modified());
    CHECK(store.flush());
    CHECK(persist.saves == 1);
}
