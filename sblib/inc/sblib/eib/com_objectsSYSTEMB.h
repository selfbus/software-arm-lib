/*
 *  com_objects.h - EIB Communication objects.
 *
 *  Copyright (c) 2014 Stefan Taferner <stefan.taferner@gmx.at>
 *
 *
 **  last update: Jan. 2021 Horst Rauch
 *               - added some explanation on the functions of this interface between
 *                 the user application and the communication functions of the knx bus.
 *               - changed some function for the transmission of object from
 *               user appl. to knx bus and vice versa as there was an endless loop in some cases
 *
 *  This program is the main interface for the communication of the user application of the knx bus device,
 *  based on the functions of a BCUx or BIMx provided by the complete library.
 *  The basic interface as describe in knx spec 3.3.7, 3.4.1, 3.5.1 is hidden by some functions to write and read
 *  certain object types. We include some parts of these specs for a better understanding of the interface functions.
 *
 *  The interface between the user application and the knx system is based on so called GroupObjects
 *  (GO, also communication objects). The GroupObject Server act as an interface between the user application and
 *  the application layer of the knx stack. As the (communication) stack layers and the knx bus system has no information
 *  on the type and characteristics of a GO from the user application, data is provided by the
 *  user appl. and partly configured by the ETS.
 *
 *  The detailed handling of the GO flags and configuration is hidden within the module from user application.
 *  Only ObjectRead, ObjectWrite and ObjectUpdate are mainly used by the user application.
 *
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */
#ifndef SBLIB_KNX_COM_OBJECTS_SYSTEMB_H_
#define SBLIB_KNX_COM_OBJECTS_SYSTEMB_H_

#include <sblib/eib/com_objectsMASK0701.h>

class BcuDefault;

class ComObjectsSYSTEMB : public ComObjectsMASK0701
{
public:
    explicit ComObjectsSYSTEMB(BcuDefault* bcuInstance) : ComObjectsMASK0701(bcuInstance) {}

    inline const ComConfig& objectConfig(int objno) override;

protected:
    /**
     * @brief Number of group objects, read from the 2 octet length of the group object table.
     *
     * @return The number of group objects, 0 without a group object table.
     */
    int objectCount() override;

    int objectSize(int objno) override;
    uint8_t* objectValuePtr(int objno) override;
    void processGroupTelegram(uint16_t addr, int apci, uint8_t* tel, int trg_objno) override;

    /**
     * @brief Group address of the first association of the group object, in the table layout of SYSTEM B.
     *
     * @param objno - the number of the group object, ASAP - 1
     * @return The group address, or 0 if none found.
     */
    int firstObjectAddr(int objno) const override;

    uint8_t* objectConfigTable() override;
    uint8_t* objectFlagsTable() override;
};

#endif /* SBLIB_KNX_COM_OBJECTS_SYSTEMB_H_ */
