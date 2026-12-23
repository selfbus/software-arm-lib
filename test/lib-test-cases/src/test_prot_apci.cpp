/**************************************************************************//**
 * @addtogroup SBLIB_MAIN_GROUP Selfbus library
 * @defgroup SBLIB_UNIT_TEST Unit tests
 * @ingroup SBLIB_MAIN_GROUP
 * @brief   Catch unit test for APCI processing
 * @details
 *
 *
 * @{
 *
 * @file   test_prot_apci.cpp
 * @author Darthyson <darth@maptrack.de> Copyright (c) 2022
 * @bug No known bugs.
 ******************************************************************************/

/*
 This program is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License version 3 as
 published by the Free Software Foundation.
 ---------------------------------------------------------------------------*/

#include <sblib/eib/apci.h>
#include <sblib/internal/bootloader_commands.h>
#include <protocol.h>

#include <catch.hpp> // If possible, include catch.hpp as last header


#define MANUFACTURER (0x0004)
#define DEVICE       (0x2060)
#define VERSION      (0x01)

#define OWN_KNX_ADDRESS (0xA000) // own address 10.0.0

static void tc_setup(Telegram* tel, uint16_t telCount)
{
    // bcuUnderTest->setTL4State(TLayer4::CLOSED); // to "reset" connection for next test
    bcuUnderTest->setOwnAddress(OWN_KNX_ADDRESS);
    telegramPreparation(bcuUnderTest, tel, telCount);
}

static Telegram apciAdcReadPduTelegrams[] =
{
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX, 7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_ADC_READ_PDU
    {TEL_RX, 9, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x62, 0x41, 0x80, 0x89}},
    // 3. Check T_ACK, loop() once so APCI_ADC_RESPONSE_PDU will be send
    {TEL_TX, 7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. APCI_ADC_RESPONSE_PDU
    {TEL_TX, 11, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x64, 0x41, 0xC0, 0x89, 0x00, 0x00}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciMemoryReadTelegrams[] =
{
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX, 7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_MEMORY_READ_PDU count = 2, address = (BCU1: 0x105, BIM112: 0x3F05) (UserEeprom.deviceTypeH and UserEeprom.deviceTypeL)
    {TEL_RX, 10, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x64, 0x42, 0x02, 0x01, 0x05}},
    // 3. Check T_ACK, loop() once so APCI_MEMORY_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. APCI_MEMORY_RESPONSE_PDU count = 2, address = (BCU1: 0x105, BIM112: 0x3F05), value = DEVICE = 0x2060
    {TEL_TX, 12, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x65, 0x42, 0x42, 0x01, 0x05, 0x20, 0x60}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciMemoryWriteTelegrams[] =
{
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX, 7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_MEMORY_WRITE_PDU count = 2, address = (BCU1: 0x105, BIM112: 0x3F05), value = 0xCDEF
    {TEL_RX, 12, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x66, 0x42, 0x82, 0x01, 0x05, 0xCD, 0xEF}},
    // 3. Check T_ACK, loop() once
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. APCI_MEMORY_READ_PDU count = 2, address = (BCU1: 0x105, BIM112: 0x3F05) (UserEeprom.deviceTypeH and UserEeprom.deviceTypeL)
    {TEL_RX, 10, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x64, 0x46, 0x02, 0x01, 0x05}},
    // 5. Check T_ACK, loop() once so APCI_MEMORY_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC6}},
    // 6. APCI_MEMORY_RESPONSE_PDU count = 2, address = (BCU1: 0x105, BIM112: 0x3F05), value = 0xCDEF
    {TEL_TX, 12, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x65, 0x42, 0x42, 0x01, 0x05, 0xCD, 0xEF}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciDeviceDescriptorReadTelegrams[] =
{
    // 1. APCI_DEVICEDESCRIPTOR_READ_PDU
    {TEL_RX,  8, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x03, 0x00}},
    // 2. DeviceDescriptorResponse
    {TEL_TX, 10, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x63, 0x03, 0x40, dummyMaskVersionHigh, dummyMaskVersionLow}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciDeviceDescriptorReadConnectedTelegrams[] =
{
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_DEVICEDESCRIPTOR_READ_PDU
    {TEL_RX,  8, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x43, 0x00}},
    // 3. Check T_ACK, loop() once so APCI_DEVICEDESCRIPTOR_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. DeviceDescriptorResponse
    {TEL_TX, 10, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x63, 0x43, 0x40, dummyMaskVersionHigh, dummyMaskVersionLow}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciBasicRestartTelegrams[] =
{
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_BASIC_RESTART_PDU
    {TEL_RX,  8, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x43, 0x80}},
    // 3. Check T_ACK
    {TEL_TX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. T_DISCONNECT_PDU
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x81}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciMasterResetTelegrams[] =
{
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_MASTER_RESET_PDU eraseCode = BOOTLOADER_MAGIC_ERASE == T_MASTERRESET_FACTORY_WO_IA,
    //                          channelNumber = BOOTLOADER_MAGIC_CHANNEL = 255
    {TEL_RX, 10, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x43, 0x81,  T_MASTERRESET_FACTORY_WO_IA, 255}},
    // 3. Check T_ACK, loop() once so APCI_MASTER_RESET_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. APCI_MASTER_RESET_RESPONSE_PDU => T_RESTART_NO_ERROR with 1 second, loop() once so T_DISCONNECT_PDU will be sent
    {TEL_TX, 11, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x64, 0x43, 0xA1, 0x00, 0x00, 0x01}},
    // 5. T_DISCONNECT_PDU
    {TEL_RX, 7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x81}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciAuthorizeRequestTelegrams[] =
{
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX, 7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_AUTHORIZE_REQUEST_PDU
    {TEL_RX, 8, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x43, 0xD1}},
    // 3. Check T_ACK, loop() once so APCI_AUTHORIZE_RESPONSE_PDU will be send
    {TEL_TX, 7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. APCI_AUTHORIZE_RESPONSE_PDU
    {TEL_TX, 9, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x62, 0x43, 0xD2, 0x00}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciPropertyDescriptionReadTelegrams_BCU1[] =
{
    // special BCU 1 version, which should not respond
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_PROPERTY_DESCRIPTION_READ_PDU, objIdx = 0x00 (deviceObjectProps) , propId = 0x0C (PID_MANUFACTURER_ID), index = 0x00
    {TEL_RX, 11, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x43, 0xD8, 0x00, 0x0C, 0x00}},
    // 3. Check T_ACK, loop() once so APCI_PROPERTY_DESCRIPTION_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. Check for empty TX-Response
    {CHECK_TX_BUFFER, 0, 0, 0, NULL, {}},
    // 5.
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciPropertyDescriptionReadTelegrams[] =
{
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_PROPERTY_DESCRIPTION_READ_PDU, objIdx = 0x00 (deviceObjectProps) , propId = 0x0C (PID_MANUFACTURER_ID), index = 0x00
    {TEL_RX, 11, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x43, 0xD8, 0x00, 0x0C, 0x00}},
    // 3. Check T_ACK, loop() once so APCI_PROPERTY_DESCRIPTION_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. APCI_PROPERTY_DESCRIPTION_RESPONSE_PDU
    {TEL_TX, 15, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x68, 0x43, 0xD9, 0x00, 0x0C, 0x00, 0x12, 0x00, 0x01, 0x50}},
    // 5. T_ACK for APCI_PROPERTY_DESCRIPTION_RESPONSE_PDU
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0xC2}},
    // 6. APCI_PROPERTY_DESCRIPTION_READ_PDU, objIdx = 0x03 (appObjectProps) , propId = 0x0D (PID_PROG_VERSION), index = 0x00
    {TEL_RX, 11, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x47, 0xD8, 0x03, 0x0D, 0x00}},
    // 7. Check T_ACK, loop() once so APCI_PROPERTY_DESCRIPTION_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC6}},
    // 8. APCI_PROPERTY_DESCRIPTION_RESPONSE_PDU
    {TEL_TX, 15, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x68, 0x47, 0xD9, 0x03, 0x0D, 0x00, 0x15, 0x00, 0x01, 0x50}},
    // 9. T_ACK for APCI_PROPERTY_DESCRIPTION_RESPONSE_PDU
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0xC6}},
    // 10.
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciPropertyValueReadTelegrams_BCU1[] =
{   // special BCU 1 version, which should not respond
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_PROPERTY_VALUE_READ_PDU, objIdx = 0x00 (deviceObjectProps) , propId = 0x0C (PID_MANUFACTURER_ID), count = 1, start = 1
    {TEL_RX, 12, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x43, 0xD5, 0x00, 0x0C, 0x10, 0x01}},
    // 3. Check T_ACK, loop() once so APCI_PROPERTY_VALUE_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. Check for empty TX-Response
    {CHECK_TX_BUFFER, 0, 0, 0, NULL, {}},
    // 5.
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciPropertyValueReadTelegrams[] =
{
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_PROPERTY_VALUE_READ_PDU, objIdx = 0x00 (deviceObjectProps) , propId = 0x0C (PID_MANUFACTURER_ID), count = 1, start = 1
    {TEL_RX, 12, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x43, 0xD5, 0x00, 0x0C, 0x10, 0x01}},
    // 3. Check T_ACK, loop() once so APCI_PROPERTY_VALUE_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. APCI_PROPERTY_VALUE_RESPONSE_PDU (Manufacturer)
    {TEL_TX, 14, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x67, 0x43, 0xD6, 0x00, 0x0C, 0x10, 0x01, (MANUFACTURER >> 8), (MANUFACTURER & 0xFF)}},
    // 5. T_ACK for APCI_PROPERTY_VALUE_RESPONSE_PDU
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0xC2}},

    // 6. APCI_PROPERTY_VALUE_READ_PDU, objIdx = 0x03 (appObjectProps) , propId = 0x0D (PID_PROG_VERSION), count = 1, start = 1
    {TEL_RX, 12, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x47, 0xD5, 0x03, 0x0D, 0x10, 0x01}},
    // 7. Check T_ACK, loop() once so APCI_PROPERTY_VALUE_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC6}},
    // 8. APCI_PROPERTY_VALUE_RESPONSE_PDU (Manufacturer, Device, Version)
    {TEL_TX, 17, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x6A, 0x47, 0xD6, 0x03, 0x0D, 0x10, 0x01, (MANUFACTURER >> 8), (MANUFACTURER & 0xFF), (DEVICE >> 8), (DEVICE & 0xFF), VERSION}},
    // 9. T_ACK for APCI_PROPERTY_VALUE_RESPONSE_PDU
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0xC6}},
    // 10.
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciPropertyValueWriteTelegrams_BCU1[] =
{   // special BCU 1 version, which should not respond
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_PROPERTY_VALUE_WRITE_PDU, objIdx = 0x00 (deviceObjectProps) , propId = 0x4E (PID_HARDWARE_TYPE), count = 1, start = 1, length 6
    {TEL_RX, 18, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x43, 0xD7, 0x00, 0x4E, 0x10, 0x01, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06}},
    // 3. Check T_ACK, loop() once so APCI_PROPERTY_VALUE_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. Check for empty TX-Response
    {CHECK_TX_BUFFER, 0, 0, 0, NULL, {}},
    // 5.
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciPropertyValueWriteTelegrams[] =
{
    // 1. T_CONNECT_PDU (0x80) from sourceAddr=10.0.1 to destAddr=10.0.0
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // 2. APCI_PROPERTY_VALUE_WRITE_PDU, objIdx = 0x00 (deviceObjectProps) , propId = 0x4E (PID_HARDWARE_TYPE), count = 1, start = 1, length 6
    {TEL_RX, 18, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x43, 0xD7, 0x00, 0x4E, 0x10, 0x01, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06}},
    // 3. Check T_ACK, loop() once so APCI_PROPERTY_VALUE_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // 4. APCI_PROPERTY_VALUE_RESPONSE_PDU objIdx = 0x00 (deviceObjectProps) , propId = 0x4E (PID_HARDWARE_TYPE)
    {TEL_TX, 18, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x6B, 0x43, 0xD6, 0x00, 0x4E, 0x10, 0x01, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06}},
    // 5. T_ACK for APCI_PROPERTY_VALUE_RESPONSE_PDU
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0xC2}},
    // 6. APCI_PROPERTY_VALUE_WRITE_PDU, objIdx = 0x03 (appObjectProps) , propId = 0x1B (PID_MCB_TABLE), count = 1, start = 1, length 8
    {TEL_RX, 20, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x61, 0x47, 0xD7, 0x03, 0x1B, 0x10, 0x01, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80}},
    // 7. Check T_ACK, loop() once so APCI_PROPERTY_VALUE_RESPONSE_PDU will be send
    {TEL_TX,  7, 1, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC6}},
    // 8. APCI_PROPERTY_VALUE_RESPONSE_PDU objIdx = 0x03 (appObjectProps) , propId = 0x1B (PID_MCB_TABLE)
    {TEL_TX, 20, 0, 0, NULL, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x6D, 0x47, 0xD6, 0x03, 0x1B, 0x10, 0x01, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80}},
    // 9. T_ACK for APCI_PROPERTY_VALUE_RESPONSE_PDU
    {TEL_RX,  7, 0, 0, NULL, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0xC6}},
    // 10.
    {END, 0, 0, 0, nullptr, {0}}
};

static Test_Case testCaseApciAdcReadPdu =
{
    "APCI_ADC_READ_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciAdcReadPduTelegrams
};

static Test_Case testCaseApciMemoryReadPdu =
{
    "APCI_MEMORY_READ_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciMemoryReadTelegrams
};

static Test_Case testCaseApciMemoryWritePdu =
{
    "APCI_MEMORY_WRITE_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciMemoryWriteTelegrams
};

static Test_Case testCaseApciDeviceDescriptorReadPdu =
{
    "APCI_DEVICEDESCRIPTOR_READ_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciDeviceDescriptorReadTelegrams
};

static Test_Case testCaseApciDeviceDescriptorReadConnectedPdu =
{
    "APCI_DEVICEDESCRIPTOR_READ_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciDeviceDescriptorReadConnectedTelegrams
};

static Test_Case testCaseApciBasicRestartPdu =
{
    "APCI_BASIC_RESTART_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciBasicRestartTelegrams
};

static Test_Case testCaseApciMasterResetPdu =
{
    "APCI_MASTER_RESET_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciMasterResetTelegrams
};

static Test_Case testCaseApciAuthorizeRequestPdu =
{
    "APCI_AUTHORIZE_REQUEST_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciAuthorizeRequestTelegrams
};

static Test_Case testCaseApciPropertyDescriptionReadPdu =
{
    "APCI_PROPERTY_DESCRIPTION_READ_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciPropertyDescriptionReadTelegrams
};

static Test_Case testCaseApciPropertyValueReadPdu =
{
    "APCI_PROPERTY_VALUE_READ_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciPropertyValueReadTelegrams
};

static Test_Case testCaseApciPropertyValueWritePdu =
{
    "APCI_PROPERTY_VALUE_WRITE_PDU",
    MANUFACTURER, DEVICE, VERSION,
    0,    //powerOnDelay
    NULL, // eePromSetup
    tc_setup,
    NULL,
    NULL,
    NULL,
    apciPropertyValueWriteTelegrams
};

static void setupVerifyMode(Telegram* tel, uint16_t telCount)
{
    tc_setup(tel, telCount);
    bcuUnderTest->userRam->deviceControl() |= DEVCTRL_MEM_AUTO_RESPONSE;
}

// A_Memory_Read with number > 12 does not fit into the response (maximum APDU length 15 - 3, KNX 03_03_07 3.5.3):
// response with number 0 and the requested address
static void executeMemoryReadTooMany(const BcuType bcuType, const uint8_t number)
{
    INFO("A_Memory_Read number " << static_cast<int>(number));
    Telegram telegrams[] =
    {
        {TEL_RX,  7, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
        {TEL_RX, 10, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x63, 0x42, number, 0x01, 0x05}},
        {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
        {TEL_TX, 10, 0, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x63, 0x42, 0x40, 0x01, 0x05}},
        {END, 0, 0, 0, nullptr, {0}}
    };
    Test_Case testCase = {"testCaseMemoryReadTooMany", MANUFACTURER, DEVICE, VERSION, 0, nullptr, tc_setup,
                          nullptr, nullptr, nullptr, telegrams};
    executeTest(bcuType, &testCase);
}

static Telegram apciMemoryNumber12Telegrams[] =
{
    {TEL_RX,  7, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // A_Memory_Write number = 12 with 12 data octets, the longest standard frame
    {TEL_RX, 22, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x6F, 0x42, 0x8C, 0x01, 0x30,
                                 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // A_Memory_Read number = 12 returns the written data
    {TEL_RX, 10, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x63, 0x46, 0x0C, 0x01, 0x30}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC6}},
    {TEL_TX, 22, 0, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x6F, 0x42, 0x4C, 0x01, 0x30,
                                 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C}},
    {END, 0, 0, 0, nullptr, {0}}
};

// A_Memory_Write with number not equal to the received data octets is ignored (KNX 03_03_07 3.5.4)
static Telegram apciMemoryWriteTooShortTelegrams[] =
{
    {TEL_RX,  7, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // number = 2, but only one data octet: ignored, no response
    {TEL_RX, 11, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x64, 0x42, 0x82, 0x01, 0x05, 0xCD}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // the memory is unchanged
    {TEL_RX, 10, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x63, 0x46, 0x02, 0x01, 0x05}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC6}},
    {TEL_TX, 12, 0, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x65, 0x42, 0x42, 0x01, 0x05, 0x20, 0x60}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciMemoryWriteTooLongTelegrams[] =
{
    {TEL_RX,  7, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // number = 1, but two data octets: ignored, no response
    {TEL_RX, 12, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x65, 0x42, 0x81, 0x01, 0x05, 0xCD, 0xEF}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // the memory is unchanged
    {TEL_RX, 10, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x63, 0x46, 0x02, 0x01, 0x05}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC6}},
    {TEL_TX, 12, 0, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x65, 0x42, 0x42, 0x01, 0x05, 0x20, 0x60}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciMemoryWriteNumber18Telegrams[] =
{
    {TEL_RX,  7, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // number = 18 with two data octets: ignored, no response (a 4 bit mask would read 2 and write)
    {TEL_RX, 12, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x65, 0x42, 0x92, 0x01, 0x05, 0xCD, 0xEF}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    // the memory is unchanged
    {TEL_RX, 10, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x63, 0x46, 0x02, 0x01, 0x05}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC6}},
    {TEL_TX, 12, 0, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x65, 0x42, 0x42, 0x01, 0x05, 0x20, 0x60}},
    {END, 0, 0, 0, nullptr, {0}}
};

// with active Verify Mode A_Memory_Write is answered with the written data or with number 0 (KNX 03_03_07 3.5.4)
static Telegram apciMemoryWriteVerifyModeOkTelegrams[] =
{
    {TEL_RX,  7, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    {TEL_RX, 12, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x65, 0x42, 0x82, 0x01, 0x05, 0xCD, 0xEF}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    {TEL_TX, 12, 0, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x65, 0x42, 0x42, 0x01, 0x05, 0xCD, 0xEF}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciMemoryWriteVerifyModeFailedTelegrams[] =
{
    {TEL_RX,  7, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // address 0xFFF0 is not reachable
    {TEL_RX, 11, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x64, 0x42, 0x81, 0xFF, 0xF0, 0xAA}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    {TEL_TX, 10, 0, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x63, 0x42, 0x40, 0xFF, 0xF0}},
    {END, 0, 0, 0, nullptr, {0}}
};

// without Verify Mode a failed A_Memory_Write is not answered
static Telegram apciMemoryWriteVerifyModeInactiveFailedTelegrams[] =
{
    {TEL_RX,  7, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    {TEL_RX, 11, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x64, 0x42, 0x81, 0xFF, 0xF0, 0xAA}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    {CHECK_TX_BUFFER, 0, 0, 0, nullptr, {}},
    {END, 0, 0, 0, nullptr, {0}}
};

// A_Memory_Write to Device Control (BCU 2 user RAM 0x0062, userRamBCU1.h) switches the Verify Mode itself,
// the response follows the value after the write
static Telegram apciMemoryWriteVerifyModeEnableTelegrams[] =
{
    {TEL_RX,  7, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // write DEVCTRL_MEM_AUTO_RESPONSE: Verify Mode on, response with the written data
    {TEL_RX, 11, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x64, 0x42, 0x81, 0x00, 0x62, 0x04}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    {TEL_TX, 11, 0, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x64, 0x42, 0x41, 0x00, 0x62, 0x04}},
    {END, 0, 0, 0, nullptr, {0}}
};

static Telegram apciMemoryWriteVerifyModeDisableTelegrams[] =
{
    {TEL_RX,  7, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x60, 0x80}},
    // write 0: Verify Mode off, no response
    {TEL_RX, 11, 0, 0, nullptr, {0xB0, 0xA0, 0x01, 0xA0, 0x00, 0x64, 0x42, 0x81, 0x00, 0x62, 0x00}},
    {TEL_TX,  7, 1, 0, nullptr, {0xB0, 0xA0, 0x00, 0xA0, 0x01, 0x60, 0xC2}},
    {CHECK_TX_BUFFER, 0, 0, 0, nullptr, {}},
    {END, 0, 0, 0, nullptr, {0}}
};

static void executeMemoryTest(const BcuType bcuType, const char* name, TestCaseSetup* setup, Telegram* telegrams)
{
    Test_Case testCase = {name, MANUFACTURER, DEVICE, VERSION, 0, nullptr, setup, nullptr, nullptr, nullptr, telegrams};
    executeTest(bcuType, &testCase);
}

TEST_CASE("APCI processing", "[protocol][APCI]")
{
    BcuType bcuTypeToTest;
    // BCU 1 doesn't have properties so use special telegram sets
    testCaseApciPropertyDescriptionReadPdu.telegram = apciPropertyDescriptionReadTelegrams_BCU1;
    testCaseApciPropertyValueReadPdu.telegram = apciPropertyValueReadTelegrams_BCU1;
    testCaseApciPropertyValueWritePdu.telegram = apciPropertyValueWriteTelegrams_BCU1;
    SECTION("BCU 1") {
        bcuTypeToTest = BCU_1;
        executeTest(bcuTypeToTest, &testCaseApciAdcReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciMemoryReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciMemoryWritePdu);
        executeTest(bcuTypeToTest, &testCaseApciDeviceDescriptorReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciDeviceDescriptorReadConnectedPdu);
        executeTest(bcuTypeToTest, &testCaseApciBasicRestartPdu);
        executeTest(bcuTypeToTest, &testCaseApciMasterResetPdu);
        executeTest(bcuTypeToTest, &testCaseApciAuthorizeRequestPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyDescriptionReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyValueReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyValueWritePdu);
    }

    // all other BCUs have properties so use default telegram sets
    testCaseApciPropertyDescriptionReadPdu.telegram = apciPropertyDescriptionReadTelegrams;
    testCaseApciPropertyValueReadPdu.telegram = apciPropertyValueReadTelegrams;
    testCaseApciPropertyValueWritePdu.telegram = apciPropertyValueWriteTelegrams;
    SECTION("BCU 2") {
        bcuTypeToTest = BCU_2;
        executeTest(bcuTypeToTest, &testCaseApciAdcReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciMemoryReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciMemoryWritePdu);
        executeTest(bcuTypeToTest, &testCaseApciDeviceDescriptorReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciDeviceDescriptorReadConnectedPdu);
        executeTest(bcuTypeToTest, &testCaseApciBasicRestartPdu);
        executeTest(bcuTypeToTest, &testCaseApciMasterResetPdu);
        executeTest(bcuTypeToTest, &testCaseApciAuthorizeRequestPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyDescriptionReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyValueReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyValueWritePdu);
    }

    SECTION("BCU 0x0701 (BIM112)") {
        bcuTypeToTest = BCU_0701;
        executeTest(bcuTypeToTest, &testCaseApciAdcReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciMemoryReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciMemoryWritePdu);
        executeTest(bcuTypeToTest, &testCaseApciDeviceDescriptorReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciDeviceDescriptorReadConnectedPdu);
        executeTest(bcuTypeToTest, &testCaseApciBasicRestartPdu);
        executeTest(bcuTypeToTest, &testCaseApciMasterResetPdu);
        executeTest(bcuTypeToTest, &testCaseApciAuthorizeRequestPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyDescriptionReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyValueReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyValueWritePdu);
    }

    SECTION("BCU 0x0705 (BIM112)") {
        bcuTypeToTest = BCU_0705;
        executeTest(bcuTypeToTest, &testCaseApciAdcReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciMemoryReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciMemoryWritePdu);
        executeTest(bcuTypeToTest, &testCaseApciDeviceDescriptorReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciDeviceDescriptorReadConnectedPdu);
        executeTest(bcuTypeToTest, &testCaseApciBasicRestartPdu);
        executeTest(bcuTypeToTest, &testCaseApciMasterResetPdu);
        executeTest(bcuTypeToTest, &testCaseApciAuthorizeRequestPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyDescriptionReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyValueReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyValueWritePdu);
    }

    SECTION("BCU 0x07B0") {
        bcuTypeToTest = BCU_07B0;
        executeTest(bcuTypeToTest, &testCaseApciAdcReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciMemoryReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciMemoryWritePdu);
        executeTest(bcuTypeToTest, &testCaseApciDeviceDescriptorReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciDeviceDescriptorReadConnectedPdu);
        executeTest(bcuTypeToTest, &testCaseApciBasicRestartPdu);
        executeTest(bcuTypeToTest, &testCaseApciMasterResetPdu);
        executeTest(bcuTypeToTest, &testCaseApciAuthorizeRequestPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyDescriptionReadPdu);
        executeTest(bcuTypeToTest, &testCaseApciPropertyValueReadPdu);
        ///\todo fails for SYSTEMB
        // executeTest(bcuTypeToTest, &testCaseApciPropertyValueWritePdu);
    }
}

TEST_CASE("APCI memory services check number", "[protocol][APCI]")
{
    BcuType bcuTypeToTest = BCU_1;
    SECTION("BCU 1")
    {
        bcuTypeToTest = BCU_1;
    }
    SECTION("BCU 2")
    {
        bcuTypeToTest = BCU_2;
    }
    SECTION("BCU 0x0701 (BIM112)")
    {
        bcuTypeToTest = BCU_0701;
    }
    SECTION("BCU 0x0705 (BIM112)")
    {
        bcuTypeToTest = BCU_0705;
    }

    // number is 6 bit wide (KNX 03_03_07 3.5.3), 16..63 must not be masked to 0..15
    for (const uint8_t number : {13, 14, 15, 16, 17, 63})
    {
        executeMemoryReadTooMany(bcuTypeToTest, number);
    }
    executeMemoryTest(bcuTypeToTest, "testCaseMemoryNumber12", tc_setup, apciMemoryNumber12Telegrams);
    executeMemoryTest(bcuTypeToTest, "testCaseMemoryWriteTooShort", tc_setup, apciMemoryWriteTooShortTelegrams);
    executeMemoryTest(bcuTypeToTest, "testCaseMemoryWriteTooLong", tc_setup, apciMemoryWriteTooLongTelegrams);
    executeMemoryTest(bcuTypeToTest, "testCaseMemoryWriteNumber18", tc_setup, apciMemoryWriteNumber18Telegrams);
    if (bcuTypeToTest != BCU_1)
    {
        // Verify Mode is not available for BCU 1
        executeMemoryTest(bcuTypeToTest, "testCaseMemoryWriteVerifyModeOk", setupVerifyMode,
                          apciMemoryWriteVerifyModeOkTelegrams);
        executeMemoryTest(bcuTypeToTest, "testCaseMemoryWriteVerifyModeFailed", setupVerifyMode,
                          apciMemoryWriteVerifyModeFailedTelegrams);
    }
    executeMemoryTest(bcuTypeToTest, "testCaseMemoryWriteVerifyModeInactiveFailed", tc_setup,
                      apciMemoryWriteVerifyModeInactiveFailedTelegrams);
}

TEST_CASE("APCI memory write switches the Verify Mode", "[protocol][APCI]")
{
    SECTION("Verify Mode on")
    {
        executeMemoryTest(BCU_2, "testCaseMemoryWriteVerifyModeEnable", tc_setup,
                          apciMemoryWriteVerifyModeEnableTelegrams);
    }
    SECTION("Verify Mode off")
    {
        executeMemoryTest(BCU_2, "testCaseMemoryWriteVerifyModeDisable", setupVerifyMode,
                          apciMemoryWriteVerifyModeDisableTelegrams);
    }
}

