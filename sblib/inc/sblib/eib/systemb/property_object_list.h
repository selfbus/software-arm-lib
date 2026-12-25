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
 * @file   property_object_list.h
 * @author Selfbus
 * @bug No known bugs.
 ******************************************************************************/

/*
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3 as
 *  published by the Free Software Foundation.
 */

#ifndef SBLIB_EIB_SYSTEMB_PROPERTY_OBJECT_LIST_H_
#define SBLIB_EIB_SYSTEMB_PROPERTY_OBJECT_LIST_H_

#include <cstdint>

/**
 * @brief Property identifiers of the interface objects (KNX 03_07_03 v01.04.01 4.2 and 4.3).
 * @details Only the ones the System B core needs have a name, a handler may use any other value.
 */
enum class Pid : uint8_t
{
    /// A_PropertyDescription_Read selects the property by its index (KNX 03_03_07 v02.01.01 3.4.3.1)
    None = 0,
    ObjectType = 1,         //!< PID_OBJECT_TYPE
    LoadStateControl = 5,   //!< PID_LOAD_STATE_CONTROL
    RunStateControl = 6,    //!< PID_RUN_STATE_CONTROL
    TableReference = 7,     //!< PID_TABLE_REFERENCE
    ServiceControl = 8,     //!< PID_SERVICE_CONTROL
    FirmwareRevision = 9,   //!< PID_FIRMWARE_REVISION
    SerialNumber = 11,      //!< PID_SERIAL_NUMBER
    ManufacturerId = 12,    //!< PID_MANUFACTURER_ID
    ProgramVersion = 13,    //!< PID_PROGRAM_VERSION
    DeviceControl = 14,     //!< PID_DEVICE_CONTROL
    OrderInfo = 15,         //!< PID_ORDER_INFO
    PeiType = 16,           //!< PID_PEI_TYPE
    PortConfiguration = 17, //!< PID_PORT_CONFIGURATION
    Table = 23,             //!< PID_TABLE
    Version = 25,           //!< PID_VERSION
    McbTable = 27,          //!< PID_MCB_TABLE
    ErrorCode = 28,         //!< PID_ERROR_CODE
    RoutingCount = 51,      //!< PID_ROUTING_COUNT
    MaxRetryCount = 52,     //!< PID_MAX_RETRY_COUNT
    Progmode = 54,          //!< PID_PROGMODE
    MaxApduLength = 56,     //!< PID_MAX_APDULENGTH
    HardwareType = 78       //!< PID_HARDWARE_TYPE
};

/**
 * @brief Property data types (KNX 03_07_03 v01.04.01 4), the ones the System B core needs.
 */
enum class Pdt : uint8_t
{
    Control = 0x00,      //!< PDT_CONTROL, 1 octet read, 10 octets written
    UnsignedChar = 0x02, //!< PDT_UNSIGNED_CHAR
    UnsignedInt = 0x04,  //!< PDT_UNSIGNED_INT
    UnsignedLong = 0x09, //!< PDT_UNSIGNED_LONG
    CharBlock = 0x0C,    //!< PDT_CHAR_BLOCK, the types below are numbers, sent with the most significant octet first
    Generic01 = 0x11,    //!< PDT_GENERIC_01, the generic types up to Generic20 have 1 to 20 octets
    Generic02 = 0x12,    //!< PDT_GENERIC_02
    Generic04 = 0x14,    //!< PDT_GENERIC_04
    Generic05 = 0x15,    //!< PDT_GENERIC_05
    Generic06 = 0x16,    //!< PDT_GENERIC_06
    Generic08 = 0x18,    //!< PDT_GENERIC_08
    Generic10 = 0x1A,    //!< PDT_GENERIC_10
    Generic20 = 0x24,    //!< PDT_GENERIC_20
    Version = 0x30,      //!< PDT_VERSION
    Bitset8 = 0x33,      //!< PDT_BITSET8
    Enum8 = 0x35         //!< PDT_ENUM8
};

/**
 * @brief Octets of an element of the property data type @p type (KNX 03_07_03 v01.04.01 4), 0 for a type without a
 *        fixed size.
 * @details PDT_CONTROL has 1 octet when it is read; a write holds the 10 octets of a load event.
 */
[[nodiscard]] uint8_t propertyTypeSize(Pdt type);

/**
 * @brief Interface object types (KNX 03_07_03 v01.04.01 2.2), the ones the System B core and its users need.
 */
enum class InterfaceObjectType : uint16_t
{
    Device = 0,             //!< device object
    AddressTable = 1,       //!< address table object
    AssociationTable = 2,   //!< association table object
    ApplicationProgram = 3, //!< application program object
    InterfaceProgram = 4,   //!< interface program object
    CemiServer = 8,         //!< cEMI server object
    GroupObjectTable = 9,   //!< group object table object
    KnxnetIpParameter = 11  //!< KNXnet/IP parameter object
};

/**
 * @brief A property of an interface object.
 * @details The list uses @ref id, @ref type, @ref access and the write enable flag of @ref control; the other bits
 *          of @ref control and @ref value belong to the handler of the object.
 */
struct PropertyEntry
{
    Pid id;          //!< property identifier
    Pdt type;        //!< data type
    uint8_t access;  //!< read level in bit 7..4, write level in bit 3..0 (KNX 03_03_07 v02.01.01 3.4.3.1)
    uint8_t control; //!< write enable flag, see WRITABLE_Msk, and data of the handler, see HANDLER_Msk
    uint16_t value;  //!< data of the handler

    static constexpr uint8_t WRITABLE_Msk = 0x80; //!< the property can be written
    static constexpr uint8_t HANDLER_Msk = 0x7F;  //!< bits of @ref control for the handler

    /// @return true if the property can be written
    [[nodiscard]] constexpr bool writable() const
    {
        return (control & WRITABLE_Msk) != 0;
    }

    /// @return the bits of @ref control for the handler
    [[nodiscard]] constexpr uint8_t handlerControl() const
    {
        return control & HANDLER_Msk;
    }
};

/**
 * @brief The value of an A_PropertyValue_Response (KNX 03_03_07 v02.01.01 3.4.4.1).
 */
struct PropertyResponse
{
    uint8_t* data;    //!< first octet of the value
    uint8_t capacity; //!< octets that fit at @ref data
    uint8_t length;   //!< octets of the value written to @ref data
    uint8_t count;    //!< nr_of_elem of the response
};

/**
 * @brief The content of an A_PropertyDescription_Response (KNX 03_03_07 v02.01.01 3.4.3.1).
 */
struct PropertyDescription
{
    Pid id;               //!< property identifier
    uint8_t index;        //!< property_index, the position of the property in its object
    uint8_t type;         //!< write enable flag in bit 7 (WRITE_ENABLE_Msk), data type in bit 5..0
    uint16_t maxElements; //!< max_nr_of_elem
    uint8_t access;       //!< read level in bit 7..4, write level in bit 3..0

    static constexpr uint8_t WRITE_ENABLE_Msk = 0x80; //!< write enable flag of @ref type
};

/**
 * @brief Values of the properties of interface objects, see @ref PropertyObject.
 * @details The @ref PropertyObjectList checks the object, the property and its write enable flag, answers the
 *          element 0 (the current number of elements) and PID_OBJECT_TYPE, and leaves everything else to the
 *          handler of the object.
 */
class PropertyHandler
{
public:
    PropertyHandler() = default;
    PropertyHandler(const PropertyHandler&) = delete;
    PropertyHandler& operator=(const PropertyHandler&) = delete;

    /// @return the maximum number of elements of the property (max_nr_of_elem), 1 if not overridden
    [[nodiscard]] virtual uint16_t maxElements(uint8_t objectIdx, const PropertyEntry& property);

    /// @return the current number of elements of the property (element 0), maxElements() if not overridden
    [[nodiscard]] virtual uint16_t currentElements(uint8_t objectIdx, const PropertyEntry& property);

    /**
     * @brief Reads @p count elements from the element @p start on (at least 1) into @p response.
     * @details @ref PropertyResponse::count holds @p count, @ref PropertyResponse::length 0 on the call.
     * @return false if the elements can't be read, the response then has no elements (KNX 03_03_07 v02.01.01 3.4.4.1)
     */
    virtual bool read(uint8_t objectIdx, const PropertyEntry& property, uint8_t count, uint16_t start,
                      PropertyResponse& response) = 0;

    /**
     * @brief Writes @p count elements from the element @p start on with the value of the request.
     * @details The property is write enabled. The response holds the value read back (KNX 03_03_07 v02.01.01 3.4.4.2);
     *          @ref PropertyResponse::count holds @p count, @ref PropertyResponse::length 0 on the call.
     * @param data        the value of the request
     * @param dataLength  octets of the value, less than 0 for a request that is too short
     * @return false if the elements are not written, the response then has no elements
     */
    virtual bool write(uint8_t objectIdx, const PropertyEntry& property, uint8_t count, uint16_t start,
                       const uint8_t* data, int dataLength, PropertyResponse& response) = 0;

protected:
    ~PropertyHandler() = default;
};

/**
 * @brief An interface object: object type, property table and the handler of the values.
 */
struct PropertyObject
{
    InterfaceObjectType objectType;  //!< object type, the value of PID_OBJECT_TYPE
    const PropertyEntry* properties; //!< property table, usually static constexpr in the flash
    uint8_t propertyCount;           //!< entries of @ref properties
    PropertyHandler* handler;        //!< handler of the values
};

/**
 * @brief The interface objects of a device, addressed by their index (KNX 03_03_07 v02.01.01 3.4).
 * @details The list serves A_PropertyValue_Read, A_PropertyValue_Write and A_PropertyDescription_Read. It holds no
 *          copy of the objects; a user lists the objects of the System B core first and appends own ones, e.g. a
 *          cEMI server or a KNXnet/IP parameter object.
 *          An object without a handler (PropertyObject::handler nullptr) counts as not there.
 */
class PropertyObjectList final
{
public:
    /**
     * @param objects  the interface objects, the index in this array is the object index; must outlive the list
     * @param count    number of objects
     */
    PropertyObjectList(const PropertyObject* objects, uint8_t count);
    PropertyObjectList(const PropertyObjectList&) = delete;
    PropertyObjectList& operator=(const PropertyObjectList&) = delete;

    /// @return the property @p id of the object @p objectIdx, nullptr if there is none
    [[nodiscard]] const PropertyEntry* property(uint8_t objectIdx, Pid id) const;

    /**
     * @brief A_PropertyValue_Read (KNX 03_03_07 v02.01.01 3.4.4.1).
     * @details The start index 0 reads the current number of elements as one element of 2 octets, also for a
     *          larger @p count.
     * @return false if the object, the property or the elements are not there, the response then has no elements
     */
    bool valueRead(uint8_t objectIdx, Pid id, uint8_t count, uint16_t start, PropertyResponse& response) const;

    /**
     * @brief A_PropertyValue_Write (KNX 03_03_07 v02.01.01 3.4.4.2) with the value @p data of the request.
     * @return false if the object or the property are not there, the property is not write enabled or the handler
     *         rejects the write; the response then has no elements
     */
    bool valueWrite(uint8_t objectIdx, Pid id, uint8_t count, uint16_t start, const uint8_t* data, int dataLength,
                    PropertyResponse& response) const;

    /**
     * @brief A_PropertyDescription_Read (KNX 03_03_07 v02.01.01 3.4.3.1) of the property @p id, or of the property at
     *        the index @p index if @p id is Pid::None.
     * @details A property that is not write enabled has the write level 0. The description holds the index of the
     *          property also if it is selected by @p id: the spec allows the index of the request in the response,
     *          but asks new implementations for the correct one (3.4.3.1).
     * @return false if the object or the property are not there
     */
    bool descriptionRead(uint8_t objectIdx, Pid id, uint8_t index, PropertyDescription& description) const;

private:
    /// @return the object @p objectIdx, nullptr if there is none or it has no handler
    [[nodiscard]] const PropertyObject* object(uint8_t objectIdx) const;

    const PropertyObject* const objects;
    const uint8_t count;
};

#endif /* SBLIB_EIB_SYSTEMB_PROPERTY_OBJECT_LIST_H_ */
/** @}*/
