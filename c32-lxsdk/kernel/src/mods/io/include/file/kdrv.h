#ifndef __FILE_KDRV_H
#define __FILE_KDRV_H

#include <file/kmod.h>

//! a kmodExtension that carries this magic tag holds a kdrv_header.
#define KDRV_MAGIC SFS_MAGIC('K','D','R','V')

/*! This is the structure of the module extension header for drivers.
 *  A device driver will always carry this extension that helps the 
 *  device broker to know which kind of device it can handle.
 */
struct kdrv_header {
  byte bus_offset; //!< where in the data[] field is stored the bus name.
  byte features_offset; //!< where in the data[] field starts the feature list
  byte nbfeatures; //!< how many features are there ?
  int :8; // padding.
  char data[0];
};

//! the feature information as read out of the drivers header.
/*! This structure will be processed and the name of the feature will be
 *  translated into a ioFeature structure.
 */ 
typedef struct ioKdrvFeature {
  unsigned int size:6; //!< length of the feature
  unsigned int mode:2; //!< \see ioFeatureMode
  char name[0]; //!< name of the feature follows (see size).
} ioKdrvFeature;
#endif
