/*
 *  bcu2.h - BCU 2 specific stuff.
 *
 *  Copyright (c) 2014 Stefan Taferner <stefan.taferner@gmx.at>
 *
 *
 *
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */
#ifndef SBLIB_KNX_BCU2_H_
#define SBLIB_KNX_BCU2_H_

#include <sblib/eib/bcu1.h>
#include <sblib/eib/userEepromBCU2.h>
#include <sblib/eib/userRamBCU2.h>
#include <sblib/eib/propertiesBCU2.h>
#include <sblib/eib/com_objectsBCU2.h>
#include <sblib/eib/addr_tablesBCU2.h>

/**
 * Class for controlling all BCU related things.
 *
 * In order to use the EIB bus, you need to call bcu.begin() once in your application's
 * setup() function.
 */
class BCU2 : public BcuDefault
{
public:
    BCU2();
    BCU2(UserRamBCU2* userRam, UserEepromBCU2* userEeprom, ComObjectsBCU2* comObjects, AddrTablesBCU2* addrTables, PropertiesBCU2* properties);

    /**
     * Begin using the EIB bus coupling unit, and set the manufacturer-ID, device type,
     * program version and a optional read-only CommObjectTable address which
     * can't be changed by ETS/KNX telegrams
     *
     * @param manufacturer - the manufacturer ID (16 bit)
     * @param deviceType - the device type (16 bit)
     * @param version - the version of the application program (8 bit)
     * @param readOnlyCommObjectTableAddress - optional (16bit), to set a read-only CommObjectTable address which won't be changed by KNX telegrams
     *                                         This is a workaround for ETS product databases, which send the "wrong" ComObjectTable address.
     *                                         Compare inside the extracted *.knxprod product database M-xxxx_x_xxxx-xx-xxxx.xml
     *                                         node <KNX/ManufacturerData/Manufacturer/ApplicationPrograms/ApplicationProgram/Static/ComObjectTable CodeSegment="M-xxxx_x-xxxx-xx-xxxx_xx-HHHH"
     *                                         HHHH = communication object table address in hexadecimal
     *                                         and
     *                                         node <KNX/ManufacturerData/Manufacturer/ApplicationPrograms/ApplicationProgram/Static/LoadProcedures/LdCtrlTaskSegment LsmIdx="3" Address="dddddd" />
     *                                         dddddd = communication object table address in decimal ETS wants us to use
     *                                         convert dddddd to hexadecimal => WWWW
     *                                         in case HHHH != WWWW ,
     *                                         use bcu.begin(MANUFACTURER, DEVICETYPE, APPVERSION, 0xHHHH) to set the correct read-only ComObjectTable address (HHHH)
     */
    virtual void begin(int manufacturer, int deviceType, int version, uint16_t readOnlyCommObjectTableAddress);

    /**
     * Begin using the EIB bus coupling unit, and set the manufacturer-ID, device type,
     * program version and a optional read-only CommObjectTable address which
     * can't be changed by ETS/KNX telegrams
     *
     * @param manufacturer - the manufacturer ID (16 bit)
     * @param deviceType - the device type (16 bit)
     * @param version - the version of the application program (8 bit)
     */
    void begin(int manufacturer, int deviceType, int version) override;

    bool applicationRunning() const override;

    /**
     * Set our own physical address. Normally the physical address is set by ETS when
     * programming the device.
     *
     * @param addr - the physical address
     */
    void setOwnAddress(uint16_t addr) override;

    /**
     * Process a broadcast telegram.
     */
    bool processBroadCastTelegram(ApciCommand apciCmd, unsigned char* telegram, uint8_t telLength) override;

    //  BCU 2, mask version 2.0
    unsigned short getMaskVersion() const override { return 0x20; }

    /**
     * Get the read-only CommObjectTable address, which can be set calling Begin(...)
     * @return The read-only CommObjectTable address which can't be changed by KNX telegrams
     */
    uint16_t getCommObjectTableAddressStatic() const;

    /** Start address of the user RAM when ETS talks with us. */
    const int userRamStartDefault = 0;

    /** The size of the user RAM in bytes. */
    const int userRamSize = 0x100;
    /** How many bytes have to be allocated at the end of the RAM
        for shadowed values
    */
    const int userRamShadowSize = 0;

    /** The start of the HighRam, will be ignored by us, its only needed for device programming */
    const int highRamStart = 0x0900;

    /** The length of the HighRam */
    const int highRamLength = 0xBC;

    /**
     * Set the hardware type (Object ID 0, Property 78 (PID_HARDWARE_TYPE) formerly done by memcpy(userEeprom.order()...)
     *
     * @param hardwareType  Buffer containing the hardware type
     * @param size          Size of the provided buffer
     */
    virtual void setHardwareType(const uint8_t* hardwareType, uint8_t size);

    UserRamBCU2* userRam;

    UserEepromBCU2* userEeprom;

    PropertiesBCU2* properties;

protected:
    /**
     * @brief Tell whether the address table holds the individual address behind its 1 octet length.
     *
     * Only then setOwnAddress() writes and begin() reads the individual address in the address table
     * while the address table is loading.
     *
     * @return true if the address table holds the individual address
     */
    [[nodiscard]] virtual bool ownAddressInAddrTable() const;

    /**
     * Processes @ref APCI_PROPERTY_VALUE_READ_PDU,
     *           @ref APCI_PROPERTY_VALUE_WRITE_PDU,
     *           @ref APCI_PROPERTY_DESCRIPTION_READ_PDU telegrams.
     *
     * For all other telegrams @ref BcuDefault::processApci is invoked.
     *
     * @param apciCmd       @ref ApciCommand of the telegram
     * @param telegram      The APCI-telegram
     * @param telLength     Telegram length
     * @param sendBuffer    Pointer to the buffer for a potential response telegram
     * @return True if a response telegram was prepared, otherwise false
     */
    bool processApci(ApciCommand apciCmd, unsigned char* telegram, uint8_t telLength, uint8_t* sendBuffer) override;

    void sendApciIndividualAddressSerialNumberReadResponse();

    uint16_t commObjectTableAddressStatic = 0; //!> The read-only CommObjectTable address which can't be changed by KNX telegrams
};

#endif /* SBLIB_KNX_BCU2_H_ */
