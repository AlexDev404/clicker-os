

#ifndef __SYS_DRIVERS_H
#define __SYS_DRIVERS_H

typedef enum ioFeatureMode {
  IOF_END,
  IOF_REQUEST, //!< the object (driver or device) require the feature
  IOF_PROVIDE, //!< the object (driver or device) offers the feature
  IOF_SUPPORT, //!< the device will have added value if the driver provides it.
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
   *   
   */
  char *description; //!< a textual description of the feature.
} ioFeature;


typedef struct ioBusNfo {
  char *name; //!< identifies the bus name.
  struct ioDriverNfo* drivers;//!< which are the drivers available for this bus
} ioBusNfo;


//! information kept about an available driver.
/*! The ioBroker component analyzes KDRV modules and create summary of their
 *  abilities. When a device will need a driver later, we will simply have to
 *  look at the ioDriverNfo structures to know which one should be loaded :)
 */
typedef struct ioDriverNfo {
  char *name;  //!< identifies the driver (for loading)
  kdsModule *loaded; //!< name under which the module has been loaded.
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
} ioDeviceNfo;


#endif
