#ifndef __SYS_DRIVERS_H
#define __SYS_DRIVERS_H

#include <sys/kds.h>

//! identifies a device.
typedef unsigned ioDevID;


/*!  ata_device: PROVIDE(LBA), ata_driver: REQUEST(LBA)
 *     the driver cannot work if the device doesn't have the feature
 *
 *   usb_device: REQUEST(VIDxxxx), usb_driver: PROVIDE(VIDxxxx)
 *     the device requires a compliant driver, but the driver could
 *     provide the software for several devices.
 *
 *   ata_device: PROVIDE(UDMA,+4), ata_driver: SUPPORT(UDMA)
 *     the device has a feature that gives +value when supported by
 *     the driver, though not mandatory (i.e. if no driver supports
 *     it, then we'll work without it :)
 */
typedef enum ioFeatureMode {
  IOF_END,
  IOF_REQUEST, //!< the object (driver or device) require the feature
  IOF_PROVIDE, //!< the object (driver or device) offers the feature
  IOF_SUPPORT, //!< the driver informs that it can handle the feature, but that it is not mandatory.
 
  IOF_INVALID, //!< this one can no longer be used.
} ioFeatureMode;


//! internal representation of a device or driver feature.
/*! feature names are resolved using system.io.features.*
 *  see also ioKdrvFeature structure for the file version
 */

typedef struct ioFeature {
  enum ioFeatureMode mode; //!< the kind of feature operation
  int serial; //!< serial number for this feature.
  /*!< every feature's name is registered as a KDS_SERIAL into
   *   system.io.features.* 
   */
  int extra; //!< if an "extra" value is stored after the feature name
  /*!< such 'extra' values are used (for instance) by the BOOTLOAD request
   *   for "provide", this is the "added value" for the feature.
   */
  char *description; //!< a textual description of the feature.
} ioFeature;


typedef struct ioBusNfo {
  char *name; //!< identifies the bus name.
  struct ioDriverNfo* drivers;//!< which are the drivers available for this bus
} ioBusNfo;


struct ioDeviceNfo;

typedef kStatus (ioCtrlAddDevice)(struct ioDeviceNfo*);
typedef kStatus (ioCtrlDelDevice)(struct ioDeviceNfo*);
typedef struct ioDeviceNfo* (ioCtrlListDevice)(int n);

//! this is the structure the driver returns when it is enabled.
/*! we can use that structure to add and remove devices to the driver.
 */
typedef struct ioDriverControl {
  ioCtrlAddDevice *add;
  ioCtrlDelDevice *del;
  ioCtrlListDevice *list;
} ioDriverControl;




//! information kept about an available driver.
/*! The ioBroker component analyzes KDRV modules and create summary of their
 *  abilities. When a device will need a driver later, we will simply have to
 *  look at the ioDriverNfo structures to know which one should be loaded :)
 */
typedef struct ioDriverNfo {
  char *name;  //!< identifies the driver (for loading)
  
  kdsModule *loaded; //!< name under which the module has been loaded.
  ioDriverControl *ctrl; //!< controller used to attach/detach devices.
  ioBusNfo *bus;   //!< identifies the bus on which the driver applies.
  ioFeature *features; //!< what do the driver offers/requests ?
  /*! the features are stored in an array. 
   *  XXX: how do we know the array's size ?
   *  does it ends with "IOF_END" ?
   */
  struct ioDriverNfo *next;
} ioDriverNfo;



//! this is what the ioBroker expects to know from a device.
/*! The Bus Driver has the role of scanning hardware and reporting every
 *  discovered device as a ioDeviceNfo. The ioDeviceNfo may be submitted
 *  to the ioBroker in order to find a driver that will best match it.
 */
typedef struct ioDeviceNfo {
  char *pname; //!< identifies the device (mainly for display purpose)
  ioBusNfo *bus; //!< identifies the bus which the driver is attached to.

  ioFeature *features; //!< feature list for the device.
  /*! the feature list will tell the requirements for using the device.
   *  it can hold IO_PROVIDE entries (telling what the device is able to
   *  offer to the driver), IO_SUPPORT (requesting a feature from the driver.
   *  if the feature is offered, then "extra" is the additionnal utility of
   *  the driver for this device.) and IO_REQUIRE (strongly requesting the
   *  driver to offer a feature).
   */

  void* data; //!< bus-specific identification data.
  /*! the "data" usually carry whatever the driver will need in order to
   *  use the device, like addressing information, capacity, geometry, etc.
   */

  kdsNamer* config;    //!< to store configuration stuff.
  /*!< drivers can use this to store informations they detected about the
   *   device that clients might whish to lookup.
   */
} ioDeviceNfo;

char* ioPrintFeatures(ioFeature* list);

#endif
