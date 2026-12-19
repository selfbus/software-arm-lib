/*
 This program is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License version 3 as
 published by the Free Software Foundation.
 ---------------------------------------------------------------------------*/

#include "sblib/eib/knx_lpdu.h"
#include "sblib/eib/knx_npdu.h"
#include "sblib/eib/knx_tpdu.h"
#include "sblib/bits.h"
#include "sblib/utils.h"


constexpr uint8_t LPDU_CONTROL_BYTE = 0;
constexpr uint8_t LPDU_SENDER_HIGH_BYTE = 1;
constexpr uint8_t LPDU_SENDER_LOW_BYTE = 2;
constexpr uint8_t LPDU_DESTINATION_HIGH_BYTE = 3;
constexpr uint8_t LPDU_DESTINATION_LOW_BYTE = 4;

constexpr uint8_t MASK_REPEATED = 1 << 5;
constexpr uint8_t MASK_FRAMETYPE = 1 << 7;

// An extended frame has the extended control field (CTRLE) in octet 1, its addresses follow one octet later
// (KNX 03_02_02 v01.03.03 2.2.5.1, p. 29)
constexpr uint8_t LPDU_EXTENDED_ADDRESS_OFFSET = 1;

constexpr uint8_t MASK_STANDARD_LENGTH = 0x0f;   // length field in octet 5 of a standard frame (2.2.4.1, p. 27)
constexpr uint8_t LPDU_EXTENDED_LENGTH_BYTE = 6; // length field (LG) of an extended frame (2.2.5.1, p. 29)

constexpr uint8_t LPDU_EXTENDED_CONTROL_BYTE = 1;      // extended control field (CTRLE) (2.2.5.3, p. 29)
constexpr uint8_t MASK_EXTENDED_FRAME_FORMAT = 0x0f;   // extended frame format (EFF), bits 0..3 of CTRLE

/**
 * Offset of the address octets of a telegram from those of a standard frame
 * @param telegram Pointer to the telegram buffer, the frame type must be set
 * @return 0 for a standard frame, 1 for an extended frame
 */
static uint8_t addressOffset(const uint8_t* telegram)
{
    if (frameType(telegram) == FRAME_EXTENDED)
    {
        return LPDU_EXTENDED_ADDRESS_OFFSET;
    }
    return 0;
}

void initLpdu(uint8_t* telegram, const KNXPriority newPriority, const bool newRepeated, const KNXFrameType newFrameType)
{
    telegram[LPDU_CONTROL_BYTE] = 0xB0;
    setRepeated(telegram, newRepeated);
    setPriority(telegram, newPriority);
    setFrameType(telegram, newFrameType);
}

uint8_t controlByte(const uint8_t* telegram)
{
    return telegram[LPDU_CONTROL_BYTE];
}

bool isRepeated(const uint8_t* telegram)
{
    // 5.bit not set => repeated
    return (controlByte(telegram) & MASK_REPEATED) == 0;
}

void setRepeated(uint8_t* telegram, const bool repeated)
{
    if (repeated)
    {
        // 5.bit not set => repeated
        telegram[LPDU_CONTROL_BYTE] &= static_cast<uint8_t>(~MASK_REPEATED);
    }
    else
    {
        telegram[LPDU_CONTROL_BYTE] |= MASK_REPEATED;
    }
}

KNXPriority priority(const uint8_t* telegram)
{
    // 3. and 4. bit control priority
    return static_cast<KNXPriority>(controlByte(telegram) >> 2 & 0x03);
}

void setPriority(uint8_t* telegram, const KNXPriority newPriority)
{
 // ReSharper disable once CppRedundantParentheses
    telegram[LPDU_CONTROL_BYTE] = static_cast<uint8_t>(newPriority << 2) | (telegram[LPDU_CONTROL_BYTE] & 0xF3);
}

uint16_t senderAddress(const uint8_t* telegram)
{
    const uint8_t offset = addressOffset(telegram);
    return static_cast<uint16_t>(telegram[LPDU_SENDER_HIGH_BYTE + offset] << 8 |
                                 telegram[LPDU_SENDER_LOW_BYTE + offset]);
}

void setSenderAddress(uint8_t* telegram, const uint16_t newSenderAddress)
{
    const uint8_t offset = addressOffset(telegram);
    telegram[LPDU_SENDER_HIGH_BYTE + offset] = HIGH_BYTE(newSenderAddress);
    telegram[LPDU_SENDER_LOW_BYTE + offset] = lowByte(newSenderAddress);
}

uint16_t destinationAddress(const uint8_t* telegram)
{
    const uint8_t offset = addressOffset(telegram);
    return makeWord(telegram[LPDU_DESTINATION_HIGH_BYTE + offset], telegram[LPDU_DESTINATION_LOW_BYTE + offset]);
}

void setDestinationAddress(uint8_t* telegram, const uint16_t newDestinationAddress)
{
    const uint8_t offset = addressOffset(telegram);
    telegram[LPDU_DESTINATION_HIGH_BYTE + offset] = HIGH_BYTE(newDestinationAddress);
    telegram[LPDU_DESTINATION_LOW_BYTE + offset] = lowByte(newDestinationAddress);
}

KNXFrameType frameType(const uint8_t* telegram)
{
    if (controlByte(telegram) & MASK_FRAMETYPE)
    {
        return FRAME_STANDARD;
    }

    return FRAME_EXTENDED;
}

bool isGroupAddress(const uint8_t* telegram)
{
    // address type flag (AT) in bit 7 of octet 5 of a standard frame or of CTRLE of an extended frame
    uint8_t addressTypeByte = NPDU_CONTROL_BYTE;
    if (frameType(telegram) == FRAME_EXTENDED)
    {
        addressTypeByte = LPDU_EXTENDED_CONTROL_BYTE;
    }
    return (telegram[addressTypeByte] & T_GROUP_ADDRESS_FLAG_Msk) != 0;
}

uint8_t extendedFrameFormat(const uint8_t* telegram)
{
    if (frameType(telegram) == FRAME_EXTENDED)
    {
        return telegram[LPDU_EXTENDED_CONTROL_BYTE] & MASK_EXTENDED_FRAME_FORMAT;
    }
    return 0;
}

uint16_t telegramSize(const uint8_t* telegram)
{
    if (frameType(telegram) == FRAME_EXTENDED)
    {
        return LPDU_EXTENDED_HEADER_LENGTH + telegram[LPDU_EXTENDED_LENGTH_BYTE];
    }
    return LPDU_STANDARD_HEADER_LENGTH + (telegram[NPDU_CONTROL_BYTE] & MASK_STANDARD_LENGTH);
}

void setFrameType(uint8_t* telegram, const KNXFrameType newFrameType)
{
    if (newFrameType == FRAME_EXTENDED)
    {
        // 7.bit not set => extended
        telegram[LPDU_CONTROL_BYTE] &= static_cast<uint8_t>(~MASK_FRAMETYPE);
    }
    else
    {
        telegram[LPDU_CONTROL_BYTE] |= MASK_FRAMETYPE;
    }
}

uint8_t physAddressToArea(const uint16_t address)
{
    return address >> 12 & 0x0f;
}

uint8_t physAddressToLine(const uint16_t address)
{
    return address >> 8 & 0x0f;
}

uint8_t physAddressToDevice(const uint16_t address)
{
    return address & 0xff;
}

uint8_t mainGroupAddress(const uint16_t address)
{
    return highByte(address) >> 3;
}

uint8_t middleGroupAddress(const uint16_t address)
{
    return highByte(address) & 0x07;
}

uint8_t lowGroupAddress(const uint16_t address)
{
    return lowByte(address);
}
