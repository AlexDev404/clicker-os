

#ifndef __SYS_DRIVERS_H
#define __SYS_DRIVERS_H

typedef enum ioFeatureMode {
  IOF_END,
  IOF_REQUEST, //!< the object (driver or device) require the feature
  IOF_PROVIDE, //!< the object (driver or device) offers the feature
  IOF_SUPPORT, //!< the device will have added value if the driver provides it.
} ioFeatureMode;

//! the feature information as read out of the drivers header.
/*! This structure will be processed and the name of the feature will be
 *  translated into a ioFeature structure.
 */ 
typedef struct ioKdrvFeature {
  unsigned int size:6; //!< length of the feature
  unsigned int mode:2; //!< \see ioFeatureMode
  char name[0]; //!< name of the feature follows (see size).
} ioKdrvFeature;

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
} ioFeature;


typedef struct ioBusNfo {
  char *name; //!< identifies the bus name.
  struct ioDriverNfo* drivers;//!< which are the drivers available for this bus
} ioBusNfo;


//! information kept about an available driver.
/*! 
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

#endif
