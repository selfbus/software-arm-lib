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
 * @file   layout.h
 * @author Selfbus
 * @bug No known bugs.
 ******************************************************************************/

/*
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */

#ifndef SBLIB_EIB_SYSTEMB_LAYOUT_H_
#define SBLIB_EIB_SYSTEMB_LAYOUT_H_

#include <cstdint>

/**
 * @brief Layout of the non-volatile memory of a System B device (mask 07B0h), see @ref SystemBStore.
 * @details The memory starts at @ref start and is @ref size octets long. Its head keeps the load states, the table
 *          addresses, the memory control blocks (MCB), the sizes of the allocated segments, the error codes and the
 *          authorization keys; the data relative allocation (KNX 03_05_03 v02.01.01 3.5.1.2) hands out
 *          [@ref allocationStart, @ref allocationEnd). The offsets of the head are relative to @ref start. Each user
 *          defines its layout as a constant.
 */
struct SystemBLayout
{
    /// Number of tables with a segment: address table, association table, communication objects table, EIB object
    /// table (application program 1) and communication objects segment 0 (application program 2), in this order
    static constexpr uint32_t TABLE_COUNT = 5;

    uint32_t start;           //!< address of the first octet
    uint32_t size;            //!< number of octets
    uint32_t allocationStart; //!< first address of the allocation range
    uint32_t allocationEnd;   //!< address behind the last octet of the allocation range

    uint32_t loadStateOffset; //!< load state of the interface object 0, the others follow, one octet each
    uint32_t loadStateCount;  //!< number of load states

    /// address of each table, 2 octets with the low octet first
    uint32_t tableAddrOffsets[TABLE_COUNT];

    uint32_t mcbFieldOffset;                //!< element 1 of the MCB of table 0, all elements follow; not 0
    uint32_t mcbElementCounts[TABLE_COUNT]; //!< number of elements of the MCB of each table, at least 1
    uint32_t allocationSizeOffset;          //!< size of the allocated segment of table 0, the others follow
    uint32_t errorCodeOffset;               //!< error code of table 0, the others follow, one octet each
    uint32_t keyTableOffset;                //!< key of the access level 0, the keys of the next levels follow
    uint32_t keyLevels;                     //!< number of access levels with a key

    /**
     * @brief Offset of an element of the MCB of a table.
     * @param tableIdx  0 to TABLE_COUNT - 1
     * @param element   1 to mcbElementCounts[tableIdx], like the start index of PID_MCB_TABLE
     * @return the offset of the first octet of the element, 0 if @p tableIdx or @p element is invalid
     */
    [[nodiscard]] constexpr uint32_t mcbElementOffset(const uint32_t tableIdx, const uint32_t element) const
    {
        if ((tableIdx >= TABLE_COUNT) || (element == 0) || (element > mcbElementCounts[tableIdx]))
        {
            return 0;
        }

        uint32_t offset = mcbFieldOffset;
        for (uint32_t idx = 0; idx < tableIdx; idx++)
        {
            offset += mcbElementCounts[idx] * MCB_ELEMENT_SIZE;
        }
        return offset + (element - 1) * MCB_ELEMENT_SIZE;
    }

    /// @return the offset behind the last element of the MCB field
    [[nodiscard]] constexpr uint32_t mcbFieldEndOffset() const
    {
        const uint32_t last = TABLE_COUNT - 1;
        return mcbElementOffset(last, mcbElementCounts[last]) + MCB_ELEMENT_SIZE;
    }

    /// Octets of an element of an MCB (KNX 03_05_01 v01.10.01 4.2.27, Table 12)
    static constexpr uint32_t MCB_ELEMENT_SIZE = 8;
    static constexpr uint32_t MCB_SIZE_OFFSET = 0;        //!< segment size, 4 octets big endian
    static constexpr uint32_t MCB_CRC_CONTROL_OFFSET = 4; //!< CRC control byte
    static constexpr uint32_t MCB_ACCESS_OFFSET = 5;      //!< read access bit 7..4, write access bit 3..0
    static constexpr uint32_t MCB_CRC_OFFSET = 6;         //!< CRC16-CCITT, 2 octets big endian
    static constexpr uint32_t MCB_SIZE_LENGTH = 4;        //!< octets of the segment size
    static constexpr uint32_t MCB_CRC_LENGTH = 2;         //!< octets of the CRC

    static constexpr uint32_t ALLOCATION_SIZE_LENGTH = 4; //!< octets of a segment size, big endian
    static constexpr uint32_t TABLE_ADDR_LENGTH = 2;      //!< octets of a table address, low octet first
    /// octets of a key (KNX 03_03_07 v02.01.01 3.5.8), big endian
    static constexpr uint32_t KEY_SIZE = 4;
};

#endif /* SBLIB_EIB_SYSTEMB_LAYOUT_H_ */
/** @}*/
