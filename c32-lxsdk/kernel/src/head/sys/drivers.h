

#ifndef __SYS_DRIVERS_H
#define __SYS_DRIVERS_H

typedef enum ioFeatureMode {
  IOF_END,
  IOF_REQUEST, //!< the object (driver or device) require the feature
  IOF_PROVIDE, //!< the object (driver or device) offers the feature
  IOF_SUPPORT, //!< the device will have added value if the driver provides it.
} ioFeatureMode;

typedef struct ioFeature {
  unsigned int size:6; //!< length of the feature
  unsigned int mode:2; //!< \see ioFeatureMode
  char name[0]; //!< name of the feature follows (see size).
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
  ioFeature **features; //!< what do the driver offers/requests ?
  struct ioDriverNfo *next;
} ioDriverNfo;

#endif
