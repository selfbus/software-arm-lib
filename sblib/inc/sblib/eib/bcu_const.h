/*
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 2 as
 *  published by the Free Software Foundation.
 */

#ifndef SBLIB_KNX_BCU_CONST_H_
#define SBLIB_KNX_BCU_CONST_H_

#include "sblib/eib/knx_lpdu.h"

#include <cstdint>

#if !defined(SBLIB_MAX_APDU_LENGTH)
    /**
     * Longest APDU (octets after the TPCI octet) the telegram buffers hold, 15..254.
     * Set by the CMake option of the same name; builds without CMake get the default.
     */
#   define SBLIB_MAX_APDU_LENGTH 15
#endif

static_assert(SBLIB_MAX_APDU_LENGTH >= LPDU_STANDARD_MAX_APDU_LENGTH &&
              SBLIB_MAX_APDU_LENGTH <= LPDU_EXTENDED_MAX_APDU_LENGTH,
              "SBLIB_MAX_APDU_LENGTH must be 15..254");

/**
 * @brief Size of a telegram buffer for an APDU of the given length, including the check octet.
 * @details Up to 15 APDU octets a standard frame is used, above an L_Data_Extended frame
 *          (KNX 03_02_02 v01.03.03 2.2.5.1, p. 28).
 * @param maxApduLength Longest APDU the buffer holds
 * @return The buffer size in octets
 */
constexpr uint16_t telegramBufferSize(const uint16_t maxApduLength)
{
    if (maxApduLength > LPDU_STANDARD_MAX_APDU_LENGTH)
    {
        return LPDU_EXTENDED_HEADER_LENGTH + maxApduLength + LPDU_CHECKSUM_LENGTH;
    }
    return LPDU_STANDARD_HEADER_LENGTH + maxApduLength + LPDU_CHECKSUM_LENGTH;
}

/** TL4, Tx/Rx KNX telegram buffer size in bytes to allocate */
constexpr uint16_t TelegramBufferSize = telegramBufferSize(SBLIB_MAX_APDU_LENGTH);

/**
 * BCU status bits for @ref status()
 * See BCU1 / BCU2 help for detailed description.
 */
enum BcuStatus
{
    BCU_STATUS_PROGRAMMING_MODE = 0x01,  //!< Programming mode: 0=normal mode, 1=programming mode
    BCU_STATUS_LINK_LAYER = 0x02,        //!< Link layer mode (1), or bus monitor mode (0)
    BCU_STATUS_TRANSPORT_LAYER = 0x04,   //!< If bit is set, transport layer is enabled
    BCU_STATUS_APPLICATION_LAYER = 0x08, //!< If bit is set, application layer is enabled
    BCU_STATUS_SERIAL_PEI = 0x10,        //!< If bit is set, serial PEI is enabled
    BCU_STATUS_USER_MODE = 0x20,         //!< If bit is set, application layer/program is enabled
    BCU_STATUS_DOWNLOAD_MODE = 0x40,     //!< If bit is set, BCU is in download mode, else normal operation
    BCU_STATUS_PARITY = 0x80,            //!< Parity bit: even parity for bits 0..6
};

#endif /* SBLIB_KNX_BCU_CONST_H_ */
