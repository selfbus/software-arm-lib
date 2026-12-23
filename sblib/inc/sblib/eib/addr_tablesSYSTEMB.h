/*
 *  addr_tables.h - BCU communication address tables.
 *
 *  Copyright (c) 2014 Stefan Taferner <stefan.taferner@gmx.at>
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */
#ifndef SBLIB_KNX_ADDR_TABLES_SYSTEMB_H_
#define SBLIB_KNX_ADDR_TABLES_SYSTEMB_H_

#include <sblib/eib/addr_tablesMASK0701.h>

class SYSTEMB;

class AddrTablesSYSTEMB : public AddrTablesMASK0701
{
public:
    explicit AddrTablesSYSTEMB(SYSTEMB* bcuInstance) : AddrTablesMASK0701((MASK0701*)bcuInstance), bcu(bcuInstance) {}

    /**
     * Get the index of a group address in the address table.
     *
     * @param addr - the address to find.
     * @return The index of the address, -1 if not found.
     *
     * @brief The address table contains the configured group addresses and our
     * own physical address. This function skips the own physical address and
     * only scans the group addresses.
     */
    int indexOfAddr(int addr) override;

    /**
     * @brief Number of group addresses, read from the 2 octet length of the address table.
     *
     * The address table of SYSTEM B holds only group addresses, no individual address.
     *
     * @return The number of group addresses, 0 without an address table.
     */
    uint16_t addrCount() override;

private:
    SYSTEMB* bcu;
};

#endif /* SBLIB_KNX_ADDR_TABLES_SYSTEMB_H_ */
