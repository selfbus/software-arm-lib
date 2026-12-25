/**************************************************************************//**
 * @addtogroup SBLIB_MAIN_GROUP Selfbus KNX-Library
 * @defgroup SBLIB_SUB_GROUP_KNX KNX
 * @ingroup SBLIB_MAIN_GROUP
 * @brief
 * @details
 *
 *
 * @{
 *
 * @file   store.h
 * @author Selfbus
 * @bug No known bugs.
 ******************************************************************************/

/*
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */

#ifndef SBLIB_EIB_SYSTEMB_STORE_H_
#define SBLIB_EIB_SYSTEMB_STORE_H_

#include "sblib/eib/systemb/layout.h"
#include "sblib/eib/systemb/persist.h"
#include <cstdint>

/**
 * @brief Non-volatile memory of a System B device: head, allocation range and persistence.
 * @details The store keeps its octets in a RAM mirror of @ref SystemBLayout::size octets, which starts at the address
 *          @ref SystemBLayout::start. It knows the layout of the head (load states, table addresses, MCBs, segment
 *          sizes, error codes, keys) and finds free space in the allocation range. Every write goes through the
 *          @ref SystemBPersist, @ref flush saves the mirror. Addresses are absolute, like the addresses of the
 *          Memory services. The store knows no BCU and no bus.
 */
class SystemBStore final
{
public:
    /**
     * @param layout   layout of the memory, must outlive the store
     * @param mirror   RAM mirror of layout.size octets
     * @param persist  keeps the mirror in non-volatile memory, must outlive the store
     */
    SystemBStore(const SystemBLayout& layout, uint8_t* mirror, SystemBPersist* persist);
    SystemBStore(const SystemBStore&) = delete;
    SystemBStore& operator=(const SystemBStore&) = delete;

    /// Fills the mirror from the persist, see @ref SystemBPersist::load; the mirror is not modified afterwards
    bool load();

    /// Load state of the interface object @p objectIdx, 0 if it has none
    [[nodiscard]] uint8_t loadState(uint32_t objectIdx) const;
    /// Sets the load state of the interface object @p objectIdx, false if it has none or the write is rejected
    bool setLoadState(uint32_t objectIdx, uint8_t state);

    /// Address of the table @p tableIdx (0 to SystemBLayout::TABLE_COUNT - 1), 0 if it is not set or invalid
    [[nodiscard]] uint32_t tableAddr(uint32_t tableIdx) const;
    /// Sets the address of the table, false if @p tableIdx is invalid or the write is rejected
    bool setTableAddr(uint32_t tableIdx, uint16_t address);

    /// Size of the allocated segment of the table, 0 if it has none or @p tableIdx is invalid
    [[nodiscard]] uint32_t allocationSize(uint32_t tableIdx) const;
    /// Sets the size of the allocated segment, false if @p tableIdx is invalid or the write is rejected
    bool setAllocationSize(uint32_t tableIdx, uint32_t size);

    /**
     * @brief Upper end of the segments of the tables in use (address and allocationSize() != 0), at least
     *        SystemBLayout::allocationStart.
     * @param exceptIdx  table whose segment is not counted, a value >= TABLE_COUNT ignores none
     * @return the first address behind the topmost segment
     */
    [[nodiscard]] uint32_t allocatedEnd(uint32_t exceptIdx) const;

    /**
     * @brief Start of the lowest segment of another table at or above @p address, size 0 segments are not counted.
     * @param exceptIdx  table to ignore, a value >= TABLE_COUNT ignores none
     * @return the start address or SystemBLayout::allocationEnd if there is none
     */
    [[nodiscard]] uint32_t nextSegmentStart(uint32_t address, uint32_t exceptIdx) const;

    /**
     * @brief Lowest address in the allocation range where a segment of @p size octets fits between the segments of
     *        the other tables.
     * @details Only segments inside the allocation range are candidates and limits, the segment of the table
     *          @p tableIdx is free. The result is never below SystemBLayout::allocationStart, and a candidate fits
     *          only if the segment ends at SystemBLayout::allocationEnd at the latest.
     * @param tableIdx  table whose segment is free, a value >= TABLE_COUNT frees none
     * @param size      size of the segment in octets
     * @return the address, or allocatedEnd() if there is no gap that is large enough; the caller checks this one
     *         against SystemBLayout::allocationEnd
     */
    [[nodiscard]] uint32_t lowestFreeAddress(uint32_t tableIdx, uint32_t size) const;

    /// Number of elements of the MCB of the table, 0 if @p tableIdx is invalid
    [[nodiscard]] uint32_t mcbElements(uint32_t tableIdx) const;
    /// Address of the element @p element (1 to mcbElements()) of the MCB, 0 if @p tableIdx or @p element is invalid
    [[nodiscard]] uint32_t mcbElementAddress(uint32_t tableIdx, uint32_t element) const;
    /// Segment size of an element of the MCB, 0 if it is invalid
    [[nodiscard]] uint32_t mcbSize(uint32_t tableIdx, uint32_t element) const;
    /// CRC control byte of an element of the MCB (KNX 03_05_01 v01.10.01 4.2.27.1.1), 0 if it is invalid
    [[nodiscard]] uint8_t mcbCrcControl(uint32_t tableIdx, uint32_t element) const;
    /// Read access (bit 7..4) and write access (bit 3..0) of an element of the MCB, 0 if it is invalid
    [[nodiscard]] uint8_t mcbAccess(uint32_t tableIdx, uint32_t element) const;
    /// CRC of an element of the MCB (KNX 03_05_01 v01.10.01 4.2.27.1.2), 0 if it is invalid
    [[nodiscard]] uint16_t mcbCrc(uint32_t tableIdx, uint32_t element) const;
    /// Sets the segment size of an element of the MCB, false if it is invalid or the write is rejected
    bool setMcbSize(uint32_t tableIdx, uint32_t size, uint32_t element);
    /// Sets the CRC of an element of the MCB, false if it is invalid or the write is rejected
    bool setMcbCrc(uint32_t tableIdx, uint16_t crc, uint32_t element);
    /// Sets the access byte of an element of the MCB, false if it is invalid or the write is rejected
    bool setMcbAccess(uint32_t tableIdx, uint8_t access, uint32_t element);
    /// Sets all octets of all elements of the MCB of the table to 0, false if it is invalid or the write is rejected
    bool clearMcb(uint32_t tableIdx);
    /**
     * @brief Sets the access byte of the MCB element 1 of the tables 0 to CHECKSUM_ONLY_TABLES - 1 to
     *        MCB_ACCESS_LOWEST_LEVEL; the access of the application programs is not fixed by the spec and stays.
     * @return false if @p tableIdx is invalid or the write is rejected
     */
    bool setDefaultMcbAccess(uint32_t tableIdx);

    /// Error code of the table (PID_ERROR_CODE, KNX 03_05_01 v01.10.01 4.2.28), 0 (no error) if @p tableIdx is invalid
    [[nodiscard]] uint8_t errorCode(uint32_t tableIdx) const;
    /// Sets the error code of the table, an unchanged value is not written; false if @p tableIdx is invalid or the
    /// write is rejected
    bool setErrorCode(uint32_t tableIdx, uint8_t code);

    /**
     * @brief Key of the access level @p level (KNX 03_03_07 v02.01.01 3.5.8).
     * @details The keys are stored inverted: a memory filled with 00h holds FFFFFFFFh, no key, the ex-factory value
     *          (03_05_02 v02.01.02 3.7.1.2.3.2.3 note 15).
     * @return the key, KEY_INVALID for a level without a key
     */
    [[nodiscard]] uint32_t accessKey(uint32_t level) const;
    /// Sets the key of the access level, KEY_INVALID removes it, an unchanged key is not written; false if the level
    /// has no key or the write is rejected
    bool setAccessKey(uint32_t level, uint32_t key);

    /// Copies @p count octets from @p address, false if they are not all inside the memory; then nothing is copied
    [[nodiscard]] bool read(uint32_t address, uint8_t* dst, uint32_t count) const;
    /// Writes @p count octets at @p address, false if they are not all inside the memory or the write is rejected
    bool write(uint32_t address, const uint8_t* src, uint32_t count);
    /// Sets @p count octets from @p address to @p value, false like write()
    bool fill(uint32_t address, uint32_t count, uint8_t value);

    /// @return true if the mirror holds octets that are not saved: a write of the store since the last load() or
    /// successful flush(), or another write the persist knows of, see @ref SystemBPersist::modified
    [[nodiscard]] bool modified() const;
    /// Saves the mirror if it is modified (see modified() and @ref SystemBPersist::save); stays modified if that fails
    bool flush();

    static constexpr uint32_t KEY_INVALID = 0xFFFFFFFF; //!< no key (KNX 03_03_07 v02.01.01 3.5.8)
    static constexpr uint32_t MCB_MAX_ELEMENTS = 3;     //!< most elements of an MCB that clearMcb() clears

    /// The address table, the association table and the group object table use the checksum of the MCB only
    /// (KNX 03_05_01 v01.10.01 4.16.8.2.6, 4.17.5.2.6, 4.18.6.2.5), they are the tables 0 to 2
    static constexpr uint32_t CHECKSUM_ONLY_TABLES = 3;

    /**
     * Access byte of the MCB of the tables that use the checksum only: read and write access at the lowest access
     * level (KNX 03_05_01 v01.10.01 4.16.8.2.6, 4.17.5.2.6, 4.18.6.2.5). The read level is in bit 7..4, the write level
     * in bit 3..0 (Table 12). SYSTEM B has 4 access levels (06 Profiles v02.01.01 4.2, feature 12), level 0 has the
     * maximum and level 3 the minimum access rights (03_03_07 v02.01.01 3.5.7). Interpretation: the spec does not say
     * whether "lowest" is the lowest number or the least rights; 33h takes the level 3 with the least rights.
     */
    static constexpr uint8_t MCB_ACCESS_LOWEST_LEVEL = 0x33;

    /// @return the layout of the memory
    [[nodiscard]] const SystemBLayout& memoryLayout() const { return layout; }

private:
    /// @return true if [address, address + count) lies inside the memory
    [[nodiscard]] bool inside(uint32_t address, uint32_t count) const;
    /// Reads a big endian value of @p length octets at the offset @p offset
    [[nodiscard]] uint32_t readBigEndian(uint32_t offset, uint32_t length) const;
    /// Writes @p value big endian with @p length octets at the offset @p offset
    bool writeBigEndian(uint32_t offset, uint32_t value, uint32_t length);
    /// Writes @p count octets at the offset @p offset through the persist, the range is checked by the caller
    bool writeOffset(uint32_t offset, const uint8_t* src, uint32_t count);
    /// @return true if a candidate address for a segment of @p size octets of the table @p tableIdx is free
    [[nodiscard]] bool segmentFits(uint32_t tableIdx, uint32_t size, uint32_t candidate) const;

    const SystemBLayout& layout;
    uint8_t* const mirror;
    SystemBPersist* const persist;
    bool changed = false; //!< see modified()

    static constexpr uint32_t FILL_CHUNK_SIZE = 16; //!< octets fill() writes at once
};

#endif /* SBLIB_EIB_SYSTEMB_STORE_H_ */
/** @}*/
