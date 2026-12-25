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
 * @file   systemb_property_object_list.cpp
 * @author Selfbus
 * @bug No known bugs.
 ******************************************************************************/

/*
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */

#include "sblib/eib/systemb/property_object_list.h"

namespace
{
    // the current number of elements (element 0) and PID_OBJECT_TYPE have 2 octets (KNX 03_03_07 v02.01.01 3.4.4.1,
    // 03_05_01 v01.10.01 4.2.1 PDT_UNSIGNED_INT)
    constexpr uint8_t UINT16_SIZE = 2;
    constexpr uint8_t BITS_PER_OCTET = 8;
    constexpr uint16_t OBJECT_TYPE_ELEMENTS = 1; //!< PID_OBJECT_TYPE has one element
    constexpr uint8_t READ_LEVEL_Msk = 0xF0;     //!< read level of the access octet (KNX 03_03_07 v02.01.01 3.4.3.1)

    /** Writes @p value with the most significant octet first as the value of @p response */
    bool putUInt16(PropertyResponse& response, const uint16_t value)
    {
        if (response.capacity < UINT16_SIZE)
        {
            return false;
        }
        response.data[0] = static_cast<uint8_t>(value >> BITS_PER_OCTET);
        response.data[1] = static_cast<uint8_t>(value);
        response.length = UINT16_SIZE;
        return true;
    }
} // namespace

uint8_t propertyTypeSize(const PropertyDataType type)
{
    const auto value = static_cast<uint8_t>(type);
    if ((type >= PDT_GENERIC_01) && (type <= PDT_GENERIC_20))
    {
        return value - static_cast<uint8_t>(PDT_GENERIC_01) + 1;
    }

    switch (type)
    {
        case PDT_CONTROL:
        case PDT_UNSIGNED_CHAR:
        case PDT_BITSET8:
        case PDT_ENUM8:
            return sizeof(uint8_t);

        case PDT_UNSIGNED_INT:
        case PDT_VERSION:
            return sizeof(uint16_t);

        case PDT_UNSIGNED_LONG:
            return sizeof(uint32_t);

        default:
            return 0;
    }
}

uint16_t PropertyHandler::maxElements([[maybe_unused]] const uint8_t objectIdx,
                                      [[maybe_unused]] const PropertyEntry& property)
{
    return 1;
}

uint16_t PropertyHandler::currentElements(const uint8_t objectIdx, const PropertyEntry& property)
{
    return maxElements(objectIdx, property);
}

PropertyObjectList::PropertyObjectList(const PropertyObject* objects, const uint8_t count) :
    objects(objects),
    count(count)
{}

const PropertyObject* PropertyObjectList::object(const uint8_t objectIdx) const
{
    // an object without a handler has no values, it is treated like an object that is not there
    if ((objectIdx >= count) || (objects[objectIdx].handler == nullptr))
    {
        return nullptr;
    }
    return &objects[objectIdx];
}

const PropertyEntry* PropertyObjectList::property(const uint8_t objectIdx, const PropertyID id) const
{
    const PropertyObject* const interfaceObject = object(objectIdx);
    if ((interfaceObject == nullptr) || (id == SELECT_BY_INDEX))
    {
        return nullptr;
    }

    for (uint8_t idx = 0; idx < interfaceObject->propertyCount; idx++)
    {
        if (interfaceObject->properties[idx].id == id)
        {
            return &interfaceObject->properties[idx];
        }
    }
    return nullptr;
}

bool PropertyObjectList::valueRead(const uint8_t objectIdx, const PropertyID id, const uint8_t count,
                                   const uint16_t start, PropertyResponse& response) const
{
    const PropertyEntry* const entry = property(objectIdx, id);
    if (entry == nullptr)
    {
        return false;
    }

    PropertyHandler* const handler = objects[objectIdx].handler;
    const bool objectType = (id == PID_OBJECT_TYPE);
    response.count = count;
    response.length = 0;
    if (start == 0)
    {
        // element 0 holds the current number of elements, the response has 1 element for any count > 0
        // (KNX 03_03_07 v02.01.01 3.4.4.1). Interpretation: a read of no element is answered like a problem,
        // nr_of_elem 0 without data (p. 63), not with the 2 octets of the element
        if (count == 0)
        {
            return false;
        }
        response.count = 1;
        uint16_t elements = OBJECT_TYPE_ELEMENTS;
        if (!objectType)
        {
            elements = handler->currentElements(objectIdx, *entry);
        }
        return putUInt16(response, elements);
    }

    if (!objectType)
    {
        return handler->read(objectIdx, *entry, count, start, response);
    }

    // the object type of the object (KNX 03_05_01 v01.10.01 4.2.1), one element
    if ((start + count - 1 > OBJECT_TYPE_ELEMENTS) || (count * UINT16_SIZE > response.capacity))
    {
        return false;
    }
    if (count == 0)
    {
        return true;
    }
    return putUInt16(response, static_cast<uint16_t>(objects[objectIdx].objectType));
}

bool PropertyObjectList::valueWrite(const uint8_t objectIdx, const PropertyID id, const uint8_t count,
                                    const uint16_t start, const uint8_t* data, const int dataLength,
                                    PropertyResponse& response) const
{
    const PropertyEntry* const entry = property(objectIdx, id);
    if ((entry == nullptr) || !entry->writable())
    {
        return false;
    }

    response.count = count;
    response.length = 0;
    return objects[objectIdx].handler->write(objectIdx, *entry, count, start, data, dataLength, response);
}

bool PropertyObjectList::descriptionRead(const uint8_t objectIdx, const PropertyID id, const uint8_t index,
                                         PropertyDescription& description) const
{
    const PropertyObject* const interfaceObject = object(objectIdx);
    if (interfaceObject == nullptr)
    {
        return false;
    }

    const PropertyEntry* entry = property(objectIdx, id);
    if ((id == SELECT_BY_INDEX) && (index < interfaceObject->propertyCount))
    {
        entry = &interfaceObject->properties[index];
    }
    if (entry == nullptr)
    {
        return false;
    }

    description.id = entry->id;
    description.index = static_cast<uint8_t>(entry - interfaceObject->properties); // also if selected by the id
    description.type = static_cast<uint8_t>(entry->type);
    description.access = entry->access;
    if (entry->writable())
    {
        description.type |= PropertyDescription::WRITE_ENABLE_Msk;
    }
    else
    {
        // Interpretation: the spec names no write level for a property that is not write enabled, it gets 0
        description.access &= READ_LEVEL_Msk;
    }

    description.maxElements = OBJECT_TYPE_ELEMENTS;
    if (entry->id != PID_OBJECT_TYPE)
    {
        description.maxElements = interfaceObject->handler->maxElements(objectIdx, *entry);
    }
    return true;
}
/** @}*/
