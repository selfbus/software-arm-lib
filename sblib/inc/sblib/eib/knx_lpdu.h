/******************************************************************************
 * @addtogroup SBLIB_MAIN_GROUP Selfbus KNX-Library
 * @defgroup SBLIB_SUB_GROUP_KNX KNX LPDU Handling
 * @ingroup SBLIB_MAIN_GROUP
 * @brief
 * @details
 *
 *
 * @{
 *
 * @file   knx_lpdu.h
 * @author Darthyson <darth@maptrack.de> Copyright (c) 2022
 * @bug No known bugs.
 ******************************************************************************/

/*
 This program is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License version 3 as
 published by the Free Software Foundation.
 ---------------------------------------------------------------------------*/

#ifndef SBLIB_KNX_LPDU_H_
#define SBLIB_KNX_LPDU_H_

#include <cstdint>

/*
 * Frame lengths, KNX 03_02_02 v01.03.03: standard frame 2.2.4.1 (p. 27), L_Data_Extended frame 2.2.5.1 (p. 29),
 * frame length 8..23 octets (standard) or 9..263 octets (extended) including the check octet 2.4.2 (p. 38),
 * length field of an extended frame 0..254, 255 is an escape code 2.2.5.6 (p. 30).
 */
constexpr uint8_t LPDU_STANDARD_HEADER_LENGTH = 7;     //!< Octets of a standard frame up to and including TPCI
constexpr uint8_t LPDU_EXTENDED_HEADER_LENGTH = 8;     //!< Octets of an extended frame up to and including TPCI
constexpr uint8_t LPDU_CHECKSUM_LENGTH = 1;            //!< Check octet at the end of a frame
constexpr uint8_t LPDU_STANDARD_MAX_APDU_LENGTH = 15;  //!< Longest APDU of a standard frame
constexpr uint8_t LPDU_EXTENDED_MAX_APDU_LENGTH = 254; //!< Longest APDU of an extended frame

/**
 * Default physical address 15.15.255
 */
constexpr uint16_t PHY_ADDR_DEFAULT = 0xffff;

/**
 * Broadcast address 0.0.0
 */
constexpr uint16_t PHY_ADDR_BROADCAST = 0;

/**
 *  KNX Priority
 */
enum KNXPriority : uint8_t
{
    PRIORITY_SYSTEM = 0,
    PRIORITY_HIGH = 1,
    PRIORITY_ALARM = 2,
    PRIORITY_LOW = 3
};

/**
 *  KNX Frame format
 */
enum KNXFrameType
{
    FRAME_STANDARD,
    FRAME_EXTENDED
};

/**
 * Initialize a KNX LPDU telegram
 * @param telegram     Pointer to the telegram buffer
 * @param newPriority  Priority level for the telegram
 * @param newRepeated  Flag indicating if this is a repeated telegram
 * @param newFrameType Frame type (standard or extended)
 */
void initLpdu(uint8_t* telegram, KNXPriority newPriority, bool newRepeated, KNXFrameType newFrameType);

/**
 * Get the control byte from a KNX telegram
 * @param telegram Pointer to the telegram buffer
 * @return The control byte value
 */
uint8_t controlByte(const uint8_t* telegram);

/**
 * Check if a telegram is repeated
 * @param telegram Pointer to the telegram buffer
 * @return true if the telegram is repeated, false otherwise
 */
bool isRepeated(const uint8_t* telegram);

/**
 * Set the repeated flag in a telegram
 * @param telegram Pointer to the telegram buffer
 * @param repeated true to mark as repeated, false otherwise
 */
void setRepeated(uint8_t* telegram, bool repeated);

/**
 * Get the priority of a telegram
 * @param telegram Pointer to the telegram buffer
 * @return The priority level of the telegram
 */
KNXPriority priority(const uint8_t* telegram);

/**
 * Set the priority of a telegram
 * @param telegram Pointer to the telegram buffer
 * @param newPriority The new priority level to set
 */
void setPriority(uint8_t* telegram, KNXPriority newPriority);

/**
 * Get the sender address from a telegram
 * @details Octets 1/2 (sender) and 3/4 (destination) of a standard frame, octets 2/3 and 4/5 of an
 *          extended frame (KNX 03_02_02 v01.03.03 2.2.4.1, p. 27, and 2.2.5.1, p. 29).
 * @param telegram Pointer to the telegram buffer, the frame type must be set
 * @return The sender's physical address
 */
uint16_t senderAddress(const uint8_t* telegram);

/**
 * Set the sender address in a telegram
 * @details Octets 1/2 (sender) and 3/4 (destination) of a standard frame, octets 2/3 and 4/5 of an
 *          extended frame (KNX 03_02_02 v01.03.03 2.2.4.1, p. 27, and 2.2.5.1, p. 29).
 * @param telegram Pointer to the telegram buffer, the frame type must be set
 * @param newSenderAddress The sender's physical address to set
 */
void setSenderAddress(uint8_t* telegram, uint16_t newSenderAddress);

/**
 * Get the destination address from a telegram
 * @details Octets 1/2 (sender) and 3/4 (destination) of a standard frame, octets 2/3 and 4/5 of an
 *          extended frame (KNX 03_02_02 v01.03.03 2.2.4.1, p. 27, and 2.2.5.1, p. 29).
 * @param telegram Pointer to the telegram buffer, the frame type must be set
 * @return The destination address (physical or group)
 */
uint16_t destinationAddress(const uint8_t* telegram);

/**
 * Set the destination address in a telegram
 * @details Octets 1/2 (sender) and 3/4 (destination) of a standard frame, octets 2/3 and 4/5 of an
 *          extended frame (KNX 03_02_02 v01.03.03 2.2.4.1, p. 27, and 2.2.5.1, p. 29).
 * @param telegram Pointer to the telegram buffer, the frame type must be set
 * @param newDestinationAddress The destination address to set
 */
void setDestinationAddress(uint8_t* telegram, uint16_t newDestinationAddress);

/**
 * Check whether the destination address of a telegram is a group address (address type flag AT)
 * @details Bit 7 of octet 5 of a standard frame, bit 7 of the extended control field (octet 1) of an
 *          extended frame (KNX 03_02_02 v01.03.03 2.2.4.4, p. 28, and 2.2.5.3, p. 29).
 * @param telegram Pointer to the telegram buffer, the frame type must be set
 * @return true for a group address, false for a physical address
 */
bool isGroupAddress(const uint8_t* telegram);

/**
 * Get the extended frame format (EFF) of a telegram
 * @details Bits 0..3 of the extended control field (octet 1) of an extended frame, 0000b for an L_Data_Extended
 *          frame with the addresses of a standard frame (KNX 03_02_02 v01.03.03 2.2.5.3, p. 29, and 2.2.5.5, p. 30).
 * @param telegram Pointer to the telegram buffer
 * @return The EFF of an extended frame, 0 for a standard frame
 */
uint8_t extendedFrameFormat(const uint8_t* telegram);

/**
 * Get the frame type from a telegram
 * @param telegram Pointer to the telegram buffer
 * @return The frame type (standard or extended)
 */
KNXFrameType frameType(const uint8_t* telegram);

/**
 * Set the frame type in a telegram
 * @param telegram Pointer to the telegram buffer
 * @param newFrameType The frame type to set (standard or extended)
 */
void setFrameType(uint8_t* telegram, KNXFrameType newFrameType);

/**
 * Get the size of a telegram, including the protocol header but excluding the checksum byte.
 * The size is calculated from the length field: bits 0..3 of octet 5 plus 7 for a standard frame,
 * octet 6 plus 8 for an extended frame (KNX 03_02_02 v01.03.03 2.2.4.1, p. 27, and 2.2.5.6, p. 30).
 * The length field is not checked against the size of the buffer.
 *
 * @param telegram Pointer to the telegram buffer, the frame type must be set
 * @return The size of the telegram, excluding the checksum byte.
 */
uint16_t telegramSize(const uint8_t* telegram);

/**
 * Return the area number of a given physical KNX address
 * @param address Individual KNX address
 * @return The area number of the individual address
 */
uint8_t physAddressToArea(uint16_t address);

/**
 * Return the line number of a given physical KNX address
 * @param address Individual KNX address
 * @return The line number of the individual address
 */
uint8_t physAddressToLine(uint16_t address);

/**
 * Return the device number of a given physical KNX address
 * @param address Individual KNX address
 * @return The device number of the individual address
 */
uint8_t physAddressToDevice(uint16_t address);

/**
 * Return the main group of a given KNX group address
 * @param address Group KNX address
 * @return The main group of the group address
 */ 
uint8_t mainGroupAddress(uint16_t address);

/**
 * Return the middle group of a given KNX group address
 * @param address Group KNX address
 * @return The middle group of the group address
 */
uint8_t middleGroupAddress(uint16_t address);

/**
 * Return the low group of a given KNX group address
 * @param address Group KNX address
 * @return The low group of the group address
 */
uint8_t lowGroupAddress(uint16_t address);

#endif /* SBLIB_KNX_LPDU_H_ */
/** @}*/
