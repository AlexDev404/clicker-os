/***************************************************************
 ** Structures for USB descriptors                            **
 **-----------------------------------------------------------**
 **                                                           **
 ** Initial release: pype@12.04.04, info source at            **
 **      http://www.beyondlogic.org/usbnutshell/usb5.htm      **
 ***************************************************************/

typedef enum {
  USB_INVALID,
  USB_DEVICE,
  USB_CONFIGURATION,
  USB_STRING,
  USB_INTERFACE,
  USB_ENDPOINT,
} usbDescriptorType;

//! the index of a string to be retrieved
typedef byte usbIndex;

//! a BCD-encoded version (VVvs) 0x0200 is USB 2.0, 0x0110 is USB 1.1
typedef word usbVersion;

//! USB Device Descriptors
/*! The device descriptor of a USB device represents the entire device. 
 *  As a result a USB device can only have one device descriptor. It 
 *  specifies some basic, yet important information about the device
 *  such as the supported USB version, maximum packet size, vendor and
 *  product IDs and the number of possible configurations the device
 *  can have.
 */
typedef struct usbDeviceDescr {
  byte lenght;            //!< Size of the Descriptor in Bytes (18 bytes)
  usbDescriptorType type; //!< Device Descriptor (0x01)
  usbVersion bcdUSB;      //!< USB Specification Number which device complies to.
  byte Class;    //!< Class Code (Assigned by USB Org)
  /*!< If equal to Zero, each interface specifies it's own class code
   *   If equal to 0xFF, the class code is vendor specified.
   *   Otherwise field is valid Class Code.
   */
  byte SubClass; //!< Subclass Code (Assigned by USB Org)
  byte Protocol; //!< Protocol Code (Assigned by USB Org)
  byte maxPacketSize;  //!< Maximum Packet Size for Zero Endpoint. 
  /*!< Valid Sizes are 8, 16, 32, 64*/
  word idVendor;        //!< Vendor ID (Assigned by USB Org)
  word idProduct;       //!< Product ID (Assigned by USB Org)
  word bcdDevice;       //!< Device Release Number

  usbIndex manufacturer;
  usbIndex product;
  usbIndex serial;
  
  byte numConfigurations; //!< Number of Possible Configurations
  
} usbDeviceDescr;

//! USB Configuration Descriptor
/*! A USB device can have several different configurations although the 
 *  majority of devices are simple and only have one. The configuration
 *  descriptor specifies how the device is powered, what the maximum
 *  power consumption is, the number of interfaces it has. 
 *  As this is a "header" to the Interface descriptors, its also feasible
 *  to have one configuration using a different transfer mode to that of
 *  another configuration.
 */
typedef struct usbConfigDescr {
  byte lenght;            //!< Size of Descriptor in Bytes
  usbDescriptorType type; //!< Configuration Descriptor (0x02)
  word totalLength;       //!< Total length in bytes of data returned
  /*!< the total length includes interfaces and endpoints descriptors
   *   depending upon this configuration.
   *   \see http://www.beyondlogic.org/usbnutshell/confsize.gif
   */

  byte numInterfaces;     //!< Number of Interfaces
  byte configurationValue;//!< Value to use as an argument to select this configuration
  usbIndex pname; //!< Index of String Descriptor describing this configuration

  unsigned :4;
  unsigned remoteWakeup:1;
  unsigned selfPowered:1;
  unsigned reserved:1;

  byte maxPower;          //!< Maximum Power Consumption in 2mA units
} usbConfigDescr;

//! USB Interface Descriptors
/*! The interface descriptor could be seen as a header or grouping of the
 *  endpoints into a functional group performing a single feature of the
 *  device.
 */
typedef struct usbInterfaceDescr {
  byte lenght;            //!< Size of Descriptor in Bytes (9)
  usbDescriptorType type; //!< Interface Descriptor (0x04)

  byte interfaceNumber;   //!< Number of Interface
  byte AlternateSetting;  //!< Value used to select alternative setting
  byte numEndpoints;      //!< Number of Endpoints used for this interface

  byte SubClass; //!< Subclass Code (Assigned by USB Org)
  byte Protocol; //!< Protocol Code (Assigned by USB Org)
  byte maxPacketSize;  //!< Maximum Packet Size for Zero Endpoint. 

  usbIndex pname;

} usbInterfaceDescr;

typedef enum {
  USBEP_TTCONTROL,
  USBEP_TTISOCHRONOUS,
  USBEP_TTBULK,
  USBEP_TTINTERRUPT,
  USBEP_TRANSFERTYPE=3,

  USBEP_STNOSYNC=0,
  USBEP_STASYNC=4,
  USBEP_ADAPTATIVE=8,
  USBEP_SYNCHRONOUS=12,
  USBEP_SYNCTYPE=12, //!< for isochronous mode only

  USBEP_UTDATA=0,
  USBEP_UTFEEDBACK=16,
  USBEP_UTEXPLICITFEEDBACK=32,
  USBEP_USAGETYPE=48, //!< for isochronous mode only

} usbEndpointType;

typedef struct usbEndpointDescr {
  byte lenght;            //!< Size of Descriptor in Bytes (7)
  usbDescriptorType type; //!< Endpoint Descriptor (0x05)
  byte address;           //!< Endpoint address
  /*!< Bits 0..3b Endpoint Number.
   *   Bits 4..6b Reserved. Set to Zero
   *   Bits 7 Direction 0 = Out, 1 = In (Ignored for Control Endpoints)
   */
  usbEndpointType attributes;
  word maxPacketSize; 
  /*!< Maximum Packet Size this endpoint is capable of sending or receiving
   */
  byte interval; //!< Interval for polling endpoint data transfers. 
  /*!< Value in frame counts. Ignored for Bulk & Control Endpoints. 
   *   Isochronous must equal 1 and field may range from 1 to 255 
   *   for interrupt endpoints.
   */
} usbEndpointDescr;


//! USB String Descriptors Languages (String Descriptor Zero)
/*! String descriptors provide human readable information and are optional. 
 *  If they are not used, any string index fields of descriptors must be set
 *  to zero indicating there is no string descriptor available.
 *
 * The strings are encoded in the Unicode format and products can be made
 * to support multiple languages. String Index 0 should return a list of
 * supported languages. A list of USB Language IDs can be found in Universal
 * Serial Bus Language Identifiers (LANGIDs) version 1.0 
 * \see http://www.usb.org/developers/data/USB_LANGIDs.pdf
 *
 * The host should read this descriptor to determine what languages are 
 * available. If a language is supported, it can then be referenced by 
 * sending the language ID in the wIndex field of a Get Descriptor(String) 
 * request.
 */
typedef struct usbStringLangsDescr {
  byte lenght;            //!< Size of Descriptor in Bytes
  usbDescriptorType type; //!< Endpoint Descriptor (0x03)
  word langID[];          //!< supported language(s) code(s)
} usbStringLangsDescr;

typedef struct usbStringDescr {
  byte lenght;            //!< Size of Descriptor in Bytes
  usbDescriptorType type; //!< Endpoint Descriptor (0x03)
  char string[];          //!< Unicode Encoded String
} usbStringDescr;
