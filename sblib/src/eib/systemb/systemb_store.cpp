/*
 *  systemb_store.cpp - Non-volatile memory of a System B device.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */

#include "sblib/eib/systemb/store.h"
#include <algorithm>
#include <cstring>

namespace
{
    constexpr uint32_t BITS_PER_OCTET = 8;
    constexpr uint32_t OCTET_MASK = 0xFF;
    constexpr uint32_t TABLE_COUNT = SystemBLayout::TABLE_COUNT;
} // namespace

SystemBStore::SystemBStore(const SystemBLayout& layout, uint8_t* mirror, SystemBPersist* persist) :
    layout(layout),
    mirror(mirror),
    persist(persist)
{}

bool SystemBStore::load()
{
    changed = false;
    return persist->load(mirror, layout.size);
}

uint8_t SystemBStore::loadState(const uint32_t objectIdx) const
{
    if (objectIdx >= layout.loadStateCount)
    {
        return 0;
    }
    return mirror[layout.loadStateOffset + objectIdx];
}

bool SystemBStore::setLoadState(const uint32_t objectIdx, const uint8_t state)
{
    if (objectIdx >= layout.loadStateCount)
    {
        return false;
    }
    return writeOffset(layout.loadStateOffset + objectIdx, &state, 1);
}

uint32_t SystemBStore::tableAddr(const uint32_t tableIdx) const
{
    if (tableIdx >= TABLE_COUNT)
    {
        return 0;
    }

    const uint32_t offset = layout.tableAddrOffsets[tableIdx];
    return (static_cast<uint32_t>(mirror[offset + 1]) << BITS_PER_OCTET) | mirror[offset];
}

bool SystemBStore::setTableAddr(const uint32_t tableIdx, const uint16_t address)
{
    if (tableIdx >= TABLE_COUNT)
    {
        return false;
    }

    const uint8_t bytes[SystemBLayout::TABLE_ADDR_LENGTH] = {static_cast<uint8_t>(address & OCTET_MASK),
                                                             static_cast<uint8_t>(address >> BITS_PER_OCTET)};
    return writeOffset(layout.tableAddrOffsets[tableIdx], bytes, SystemBLayout::TABLE_ADDR_LENGTH);
}

uint32_t SystemBStore::allocationSize(const uint32_t tableIdx) const
{
    if (tableIdx >= TABLE_COUNT)
    {
        return 0;
    }
    return readBigEndian(layout.allocationSizeOffset + tableIdx * SystemBLayout::ALLOCATION_SIZE_LENGTH,
                         SystemBLayout::ALLOCATION_SIZE_LENGTH);
}

bool SystemBStore::setAllocationSize(const uint32_t tableIdx, const uint32_t size)
{
    if (tableIdx >= TABLE_COUNT)
    {
        return false;
    }
    return writeBigEndian(layout.allocationSizeOffset + tableIdx * SystemBLayout::ALLOCATION_SIZE_LENGTH, size,
                          SystemBLayout::ALLOCATION_SIZE_LENGTH);
}

uint32_t SystemBStore::allocatedEnd(const uint32_t exceptIdx) const
{
    uint32_t end = layout.allocationStart;
    for (uint32_t idx = 0; idx < TABLE_COUNT; idx++)
    {
        const uint32_t addr = tableAddr(idx);
        const uint32_t size = allocationSize(idx);
        if ((idx == exceptIdx) || (addr == 0) || (size == 0))
        {
            continue;
        }

        const uint64_t segmentEnd = static_cast<uint64_t>(addr) + size;
        if (segmentEnd > end)
        {
            end = static_cast<uint32_t>(std::min<uint64_t>(segmentEnd, UINT32_MAX));
        }
    }
    return end;
}

uint32_t SystemBStore::nextSegmentStart(const uint32_t address, const uint32_t exceptIdx) const
{
    uint32_t next = layout.allocationEnd;
    for (uint32_t idx = 0; idx < TABLE_COUNT; idx++)
    {
        const uint32_t addr = tableAddr(idx);
        if ((idx != exceptIdx) && (addr != 0) && (allocationSize(idx) != 0) && (addr >= address) && (addr < next))
        {
            next = addr;
        }
    }
    return next;
}

bool SystemBStore::segmentFits(const uint32_t tableIdx, const uint32_t size, const uint32_t candidate) const
{
    // a candidate fits if it lies in the range, no other segment covers it and the gap up to the next segment
    // (at most up to allocationEnd) is large enough
    if ((candidate < layout.allocationStart) || (candidate > layout.allocationEnd) ||
        (size > layout.allocationEnd - candidate))
    {
        return false;
    }

    for (uint32_t idx = 0; idx < TABLE_COUNT; idx++)
    {
        const uint64_t segmentStart = tableAddr(idx);
        const uint64_t segmentEnd = segmentStart + allocationSize(idx);
        if ((idx != tableIdx) && (segmentStart != 0) && (segmentEnd != segmentStart) && (segmentStart < candidate) &&
            (segmentEnd > candidate))
        {
            return false;
        }
    }
    return size <= nextSegmentStart(candidate, tableIdx) - candidate;
}

uint32_t SystemBStore::lowestFreeAddress(const uint32_t tableIdx, const uint32_t size) const
{
    // a segment starts at the start of the allocation range or directly behind another segment
    uint32_t lowest = allocatedEnd(tableIdx);
    if (segmentFits(tableIdx, size, layout.allocationStart))
    {
        return layout.allocationStart;
    }

    for (uint32_t idx = 0; idx < TABLE_COUNT; idx++)
    {
        const uint64_t segmentEnd = static_cast<uint64_t>(tableAddr(idx)) + allocationSize(idx);
        if ((idx == tableIdx) || (tableAddr(idx) < layout.allocationStart) || (allocationSize(idx) == 0) ||
            (segmentEnd >= lowest))
        {
            continue; // not in the range, free, or not below the best candidate
        }

        if (segmentFits(tableIdx, size, static_cast<uint32_t>(segmentEnd)))
        {
            lowest = static_cast<uint32_t>(segmentEnd);
        }
    }
    return lowest;
}

uint32_t SystemBStore::mcbElements(const uint32_t tableIdx) const
{
    if (tableIdx >= TABLE_COUNT)
    {
        return 0;
    }
    return layout.mcbElementCounts[tableIdx];
}

uint32_t SystemBStore::mcbElementAddress(const uint32_t tableIdx, const uint32_t element) const
{
    const uint32_t offset = layout.mcbElementOffset(tableIdx, element);
    if (offset == 0)
    {
        return 0;
    }
    return layout.start + offset;
}

uint32_t SystemBStore::mcbSize(const uint32_t tableIdx, const uint32_t element) const
{
    const uint32_t offset = layout.mcbElementOffset(tableIdx, element);
    if (offset == 0)
    {
        return 0;
    }
    return readBigEndian(offset + SystemBLayout::MCB_SIZE_OFFSET, SystemBLayout::MCB_SIZE_LENGTH);
}

uint8_t SystemBStore::mcbCrcControl(const uint32_t tableIdx, const uint32_t element) const
{
    const uint32_t offset = layout.mcbElementOffset(tableIdx, element);
    if (offset == 0)
    {
        return 0;
    }
    return mirror[offset + SystemBLayout::MCB_CRC_CONTROL_OFFSET];
}

uint8_t SystemBStore::mcbAccess(const uint32_t tableIdx, const uint32_t element) const
{
    const uint32_t offset = layout.mcbElementOffset(tableIdx, element);
    if (offset == 0)
    {
        return 0;
    }
    return mirror[offset + SystemBLayout::MCB_ACCESS_OFFSET];
}

uint16_t SystemBStore::mcbCrc(const uint32_t tableIdx, const uint32_t element) const
{
    const uint32_t offset = layout.mcbElementOffset(tableIdx, element);
    if (offset == 0)
    {
        return 0;
    }
    return static_cast<uint16_t>(readBigEndian(offset + SystemBLayout::MCB_CRC_OFFSET, SystemBLayout::MCB_CRC_LENGTH));
}

bool SystemBStore::setMcbSize(const uint32_t tableIdx, const uint32_t size, const uint32_t element)
{
    const uint32_t offset = layout.mcbElementOffset(tableIdx, element);
    if (offset == 0)
    {
        return false;
    }
    return writeBigEndian(offset + SystemBLayout::MCB_SIZE_OFFSET, size, SystemBLayout::MCB_SIZE_LENGTH);
}

bool SystemBStore::setMcbCrc(const uint32_t tableIdx, const uint16_t crc, const uint32_t element)
{
    const uint32_t offset = layout.mcbElementOffset(tableIdx, element);
    if (offset == 0)
    {
        return false;
    }
    return writeBigEndian(offset + SystemBLayout::MCB_CRC_OFFSET, crc, SystemBLayout::MCB_CRC_LENGTH);
}

bool SystemBStore::setMcbAccess(const uint32_t tableIdx, const uint8_t access, const uint32_t element)
{
    const uint32_t offset = layout.mcbElementOffset(tableIdx, element);
    if (offset == 0)
    {
        return false;
    }
    return writeOffset(offset + SystemBLayout::MCB_ACCESS_OFFSET, &access, 1);
}

bool SystemBStore::setDefaultMcbAccess(const uint32_t tableIdx)
{
    if (tableIdx >= SystemBLayout::TABLE_COUNT)
    {
        return false;
    }
    if (tableIdx >= CHECKSUM_ONLY_TABLES)
    {
        return true;
    }
    return setMcbAccess(tableIdx, MCB_ACCESS_LOWEST_LEVEL, 1);
}

bool SystemBStore::clearMcb(const uint32_t tableIdx)
{
    const uint32_t offset = layout.mcbElementOffset(tableIdx, 1);
    if ((offset == 0) || (mcbElements(tableIdx) > MCB_MAX_ELEMENTS))
    {
        return false;
    }

    // one write for all elements, like the MCB is one property value
    const uint8_t zero[MCB_MAX_ELEMENTS * SystemBLayout::MCB_ELEMENT_SIZE] = {};
    return writeOffset(offset, zero, mcbElements(tableIdx) * SystemBLayout::MCB_ELEMENT_SIZE);
}

uint8_t SystemBStore::errorCode(const uint32_t tableIdx) const
{
    if (tableIdx >= TABLE_COUNT)
    {
        return 0;
    }
    return mirror[layout.errorCodeOffset + tableIdx];
}

bool SystemBStore::setErrorCode(const uint32_t tableIdx, const uint8_t code)
{
    if (tableIdx >= TABLE_COUNT)
    {
        return false;
    }

    if (errorCode(tableIdx) == code)
    {
        return true; // no write cycle for an unchanged value
    }
    return writeOffset(layout.errorCodeOffset + tableIdx, &code, 1);
}

uint32_t SystemBStore::accessKey(const uint32_t level) const
{
    if (level >= layout.keyLevels)
    {
        return KEY_INVALID;
    }
    return ~readBigEndian(layout.keyTableOffset + level * SystemBLayout::KEY_SIZE, SystemBLayout::KEY_SIZE);
}

bool SystemBStore::setAccessKey(const uint32_t level, const uint32_t key)
{
    if (level >= layout.keyLevels)
    {
        return false;
    }

    if (accessKey(level) == key)
    {
        return true; // no write cycle for an unchanged value
    }
    return writeBigEndian(layout.keyTableOffset + level * SystemBLayout::KEY_SIZE, ~key, SystemBLayout::KEY_SIZE);
}

bool SystemBStore::read(const uint32_t address, uint8_t* dst, const uint32_t count) const
{
    if (!inside(address, count))
    {
        return false;
    }
    memcpy(dst, mirror + (address - layout.start), count);
    return true;
}

bool SystemBStore::write(const uint32_t address, const uint8_t* src, const uint32_t count)
{
    if (!inside(address, count))
    {
        return false;
    }
    return writeOffset(address - layout.start, src, count);
}

bool SystemBStore::fill(const uint32_t address, const uint32_t count, const uint8_t value)
{
    if (!inside(address, count))
    {
        return false;
    }

    uint8_t buffer[FILL_CHUNK_SIZE];
    memset(buffer, value, FILL_CHUNK_SIZE);
    for (uint32_t done = 0; done < count; done += FILL_CHUNK_SIZE)
    {
        uint32_t chunk = count - done;
        if (chunk > FILL_CHUNK_SIZE)
        {
            chunk = FILL_CHUNK_SIZE;
        }

        if (!writeOffset(address - layout.start + done, buffer, chunk))
        {
            return false;
        }
    }
    return true;
}

bool SystemBStore::modified() const
{
    return persist->modified(changed);
}

bool SystemBStore::flush()
{
    if (!modified())
    {
        return true; // no write cycle without a change, also not for a change that is saved already
    }

    if (!persist->save(mirror, layout.size))
    {
        return false; // stays modified, the caller tries again
    }
    changed = false;
    return true;
}

bool SystemBStore::inside(const uint32_t address, const uint32_t count) const
{
    return (address >= layout.start) && (count <= layout.size) && (address - layout.start <= layout.size - count);
}

uint32_t SystemBStore::readBigEndian(const uint32_t offset, const uint32_t length) const
{
    uint32_t value = 0;
    for (uint32_t idx = 0; idx < length; idx++)
    {
        value = (value << BITS_PER_OCTET) | mirror[offset + idx];
    }
    return value;
}

bool SystemBStore::writeBigEndian(const uint32_t offset, const uint32_t value, const uint32_t length)
{
    uint8_t bytes[sizeof(uint32_t)];
    for (uint32_t idx = 0; idx < length; idx++)
    {
        bytes[idx] = static_cast<uint8_t>(value >> (BITS_PER_OCTET * (length - 1 - idx)));
    }
    return writeOffset(offset, bytes, length);
}

bool SystemBStore::writeOffset(const uint32_t offset, const uint8_t* src, const uint32_t count)
{
    const bool differs = (memcmp(mirror + offset, src, count) != 0);
    if (!persist->write(mirror, offset, src, count))
    {
        return false;
    }

    if (differs)
    {
        changed = true;
    }
    return true;
}
