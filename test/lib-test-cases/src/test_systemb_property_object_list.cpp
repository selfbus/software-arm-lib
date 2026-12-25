/*
 * Tests for PropertyObjectList, the interface objects of the System B core, with a handler of the test.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */
#include "systemb_test_constants.h"
#include <sblib/eib/systemb/property_object_list.h>
#include <cstdint>
#include <cstring>
#include <catch.hpp>

namespace
{
    constexpr uint8_t VALUE_CAPACITY = 10;    //!< value octets of a standard frame (KNX 03_03_07 3.4.4.1)
    constexpr uint16_t TEST_ELEMENTS = 4;     //!< max_nr_of_elem the handler of the test reports
    constexpr uint16_t CURRENT_ELEMENTS = 3;  //!< current number of elements the handler of the test reports
    constexpr uint8_t HANDLER_DATA = 0x05;    //!< data of the handler in the control octet of an entry
    constexpr uint8_t READ_OCTET = 0xA5;      //!< value octet the handler of the test reads
    constexpr uint8_t NOT_THERE = 7;          //!< an object index and a property index that are not there
    constexpr uint8_t PID_OF_THE_TEST = 0x40; //!< an object specific property identifier (KNX 03_07_03 4.3)

    constexpr PropertyEntry DEVICE_PROPERTIES[] =
    {
        {PID_OBJECT_TYPE, PDT_UNSIGNED_INT, ACCESS_RO, 0, 0},
        {PID_SERIAL_NUMBER, PDT_GENERIC_06, ACCESS_RO, 0, 0},
    };

    constexpr PropertyEntry IP_PROPERTIES[] =
    {
        {PID_OBJECT_TYPE, PDT_UNSIGNED_INT, ACCESS_RO, 0, 0},
        {static_cast<PropertyID>(PID_OF_THE_TEST), PDT_GENERIC_04, ACCESS_RW,
         PropertyEntry::WRITABLE_Msk | HANDLER_DATA, 0},
        {PID_TABLE, PDT_UNSIGNED_INT, ACCESS_RW, 0, 0}, // the write level is 3 but it is read only
    };

    /** Handler of the test: remembers the last call and answers with fixed values */
    class TestHandler final : public PropertyHandler
    {
    public:
        uint16_t maxElements(const uint8_t objectIdx, const PropertyEntry& property) override
        {
            lastObjectIdx = objectIdx;
            lastProperty = &property;
            return TEST_ELEMENTS;
        }

        uint16_t currentElements([[maybe_unused]] const uint8_t objectIdx,
                                 [[maybe_unused]] const PropertyEntry& property) override
        {
            return CURRENT_ELEMENTS;
        }

        bool read(const uint8_t objectIdx, const PropertyEntry& property, const uint8_t count, const uint16_t start,
                  PropertyResponse& response) override
        {
            calls++;
            lastObjectIdx = objectIdx;
            lastProperty = &property;
            lastCount = count;
            lastStart = start;
            response.data[0] = READ_OCTET;
            response.length = 1;
            return true;
        }

        bool write(const uint8_t objectIdx, const PropertyEntry& property, const uint8_t count, const uint16_t start,
                   const uint8_t* data, const int dataLength, PropertyResponse& response) override
        {
            calls++;
            lastObjectIdx = objectIdx;
            lastProperty = &property;
            lastCount = count;
            lastStart = start;
            memcpy(response.data, data, static_cast<size_t>(dataLength)); // the value read back
            response.length = static_cast<uint8_t>(dataLength);
            return true;
        }

        int calls = 0;
        uint8_t lastObjectIdx = 0;
        const PropertyEntry* lastProperty = nullptr;
        uint8_t lastCount = 0;
        uint16_t lastStart = 0;
    };

    /** A device object and a KNXnet/IP parameter object, each with its own handler */
    struct ListFixture
    {
        TestHandler deviceHandler;
        TestHandler ipHandler;
        const PropertyObject objects[2] = {
            {InterfaceObjectType::Device, DEVICE_PROPERTIES, 2, &deviceHandler},
            {InterfaceObjectType::KnxnetIpParameter, IP_PROPERTIES, 3, &ipHandler},
        };
        PropertyObjectList list{objects, 2};
        uint8_t value[VALUE_CAPACITY] = {};
        PropertyResponse response{value, VALUE_CAPACITY, 0, 0};
    };

    constexpr uint8_t IP_OBJECT = 1; //!< index of the KNXnet/IP parameter object in ListFixture
} // namespace

TEST_CASE("PropertyObjectList hands a value read to the handler of the object", "[systemb][properties]")
{
    ListFixture f;

    REQUIRE(f.list.valueRead(IP_OBJECT, static_cast<PropertyID>(PID_OF_THE_TEST), 1, 2, f.response));

    CHECK(f.ipHandler.calls == 1);
    CHECK(f.deviceHandler.calls == 0);
    CHECK(f.ipHandler.lastObjectIdx == IP_OBJECT);
    CHECK(f.ipHandler.lastProperty == &IP_PROPERTIES[1]);
    CHECK(f.ipHandler.lastCount == 1);
    CHECK(f.ipHandler.lastStart == 2);
    CHECK(f.response.count == 1);
    CHECK(f.response.length == 1);
    CHECK(f.value[0] == READ_OCTET);
}

// KNX 03_03_07 3.4.4.1: the start index 0 reads the current number of elements, one element of 2 octets
TEST_CASE("PropertyObjectList reads the current number of elements at the start index 0", "[systemb][properties]")
{
    ListFixture f;

    REQUIRE(f.list.valueRead(IP_OBJECT, static_cast<PropertyID>(PID_OF_THE_TEST), 3, 0, f.response));

    CHECK(f.ipHandler.calls == 0);
    CHECK(f.response.count == 1);
    CHECK(f.response.length == 2);
    CHECK(f.value[0] == 0);
    CHECK(f.value[1] == CURRENT_ELEMENTS);
}

// KNX 03_05_01 4.2.1: PID_OBJECT_TYPE holds the object type, PDT_UNSIGNED_INT with the high octet first
TEST_CASE("PropertyObjectList answers PID_OBJECT_TYPE from the object type", "[systemb][properties]")
{
    ListFixture f;

    REQUIRE(f.list.valueRead(IP_OBJECT, PID_OBJECT_TYPE, 1, 1, f.response));

    CHECK(f.ipHandler.calls == 0);
    CHECK(f.response.length == 2);
    CHECK(f.value[0] == 0);
    CHECK(f.value[1] == static_cast<uint8_t>(InterfaceObjectType::KnxnetIpParameter));
    CHECK_FALSE(f.list.valueRead(IP_OBJECT, PID_OBJECT_TYPE, 1, 2, f.response)); // there is one element only
}

// KNX 03_03_07 3.4.4.1: an object or a property that is not there is answered without elements
TEST_CASE("PropertyObjectList rejects an unknown object or property", "[systemb][properties]")
{
    ListFixture f;
    const uint8_t data[1] = {0};
    PropertyDescription description{};

    CHECK_FALSE(f.list.valueRead(NOT_THERE, PID_OBJECT_TYPE, 1, 1, f.response));
    CHECK_FALSE(f.list.valueRead(IP_OBJECT, PID_SERIAL_NUMBER, 1, 1, f.response));
    CHECK_FALSE(f.list.valueWrite(NOT_THERE, static_cast<PropertyID>(PID_OF_THE_TEST), 1, 1, data, 1, f.response));
    CHECK_FALSE(f.list.descriptionRead(IP_OBJECT, PID_SERIAL_NUMBER, 0, description));
    CHECK_FALSE(f.list.descriptionRead(IP_OBJECT, PropertyObjectList::SELECT_BY_INDEX, NOT_THERE, description));
    CHECK(f.list.property(IP_OBJECT, PID_SERIAL_NUMBER) == nullptr);
    CHECK(f.deviceHandler.calls == 0);
    CHECK(f.ipHandler.calls == 0);
}

// KNX 03_03_07 3.4.4.2: the response holds the value read back, a property that is not write enabled is not written
TEST_CASE("PropertyObjectList hands a write of a write enabled property to the handler", "[systemb][properties]")
{
    ListFixture f;
    const uint8_t data[4] = {0x01, 0x02, 0x03, 0x04};

    CHECK_FALSE(f.list.valueWrite(IP_OBJECT, PID_TABLE, 1, 1, data, sizeof(data), f.response));
    CHECK(f.ipHandler.calls == 0);

    REQUIRE(f.list.valueWrite(IP_OBJECT, static_cast<PropertyID>(PID_OF_THE_TEST), 1, 1, data, sizeof(data),
                              f.response));
    CHECK(f.ipHandler.calls == 1);
    CHECK(f.ipHandler.lastProperty->handlerControl() == HANDLER_DATA);
    CHECK(f.response.length == sizeof(data));
    CHECK(memcmp(f.value, data, sizeof(data)) == 0);
}

// KNX 03_03_07 3.4.3.1: write enable flag and type, max_nr_of_elem, read and write level
TEST_CASE("PropertyObjectList describes a property by its id or by its index", "[systemb][properties]")
{
    ListFixture f;
    PropertyDescription description{};

    REQUIRE(f.list.descriptionRead(IP_OBJECT, static_cast<PropertyID>(PID_OF_THE_TEST), 0, description));
    CHECK(description.id == static_cast<PropertyID>(PID_OF_THE_TEST));
    CHECK(description.type == (WRITE_ENABLE | static_cast<uint8_t>(PDT_GENERIC_04)));
    CHECK(description.maxElements == TEST_ELEMENTS);
    CHECK(description.access == ACCESS_RW);

    REQUIRE(f.list.descriptionRead(IP_OBJECT, PropertyObjectList::SELECT_BY_INDEX, 2, description));
    CHECK(description.id == PID_TABLE);
    CHECK(description.type == static_cast<uint8_t>(PDT_UNSIGNED_INT));
    CHECK(description.access == ACCESS_RO); // not write enabled: write level 0

    REQUIRE(f.list.descriptionRead(0, PropertyObjectList::SELECT_BY_INDEX, 0, description));
    CHECK(description.id == PID_OBJECT_TYPE);
    CHECK(description.maxElements == 1);
}

// KNX 03_03_07 3.4.4.1 and 3.4.3.1: an object without a handler has no values and is answered like an object that is
// not there
TEST_CASE("PropertyObjectList treats an object without a handler as not there", "[systemb][properties]")
{
    const PropertyObject objects[1] = {{InterfaceObjectType::Device, DEVICE_PROPERTIES, 2, nullptr}};
    const PropertyObjectList list(objects, 1);
    uint8_t value[VALUE_CAPACITY] = {};
    PropertyResponse response{value, VALUE_CAPACITY, 0, 0};
    PropertyDescription description{};
    const uint8_t data[1] = {0};

    CHECK_FALSE(list.valueRead(0, PID_OBJECT_TYPE, 1, 1, response));
    CHECK_FALSE(list.valueRead(0, PID_SERIAL_NUMBER, 1, 0, response));
    CHECK_FALSE(list.valueWrite(0, PID_SERIAL_NUMBER, 1, 1, data, sizeof(data), response));
    CHECK_FALSE(list.descriptionRead(0, PropertyObjectList::SELECT_BY_INDEX, 0, description));
    CHECK(list.property(0, PID_OBJECT_TYPE) == nullptr);
}
