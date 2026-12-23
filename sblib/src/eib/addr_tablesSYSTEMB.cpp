/*
 * addr_tablesSYSTEMB.cpp
 *
 *  Created on: 20.11.2021
 *      Author: dridders
 */

#include <sblib/eib/addr_tablesSYSTEMB.h>
#include <sblib/eib/systemb.h>
#include <sblib/bits.h>

int AddrTablesSYSTEMB::indexOfAddr(const int addr)
{
    uint8_t* tab = addrTable();
    int num = 0;

    if (tab)
        num = (tab[0] << 8) + tab[1];
    tab += 2;

    const int addrHigh = addr >> 8;
    const int addrLow = addr & 255;

    for (int i = 1; i <= num; ++i, tab += 2)
    {
        if (tab[0] == addrHigh && tab[1] == addrLow)
            return i;
    }

    return -1;
}

uint16_t AddrTablesSYSTEMB::addrCount()
{
    // 03_05_01 4.16.8.2.4 Table 78: the group address table starts with a 2 octet length, high octet first
    const uint8_t* table = addrTable();
    if (table == nullptr)
    {
        return (0);
    }
    return (makeWord(table[0], table[1]));
}
