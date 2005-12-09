#ifndef __IO_ERROR_H
#define __IO_ERROR_H

#include <c32/errcodes.h>

typedef enum ioError {
  KERR_IO_OK,
  //! attempt to use an inexistent device
  KERR_IO_NODEVICE=KERR_IOERROR, 
  //! attempt to use a device that isn't supported by any driver
  KERR_IO_NODRIVER,              
  //! attempt to remove a driver that has still devices attached.
  KERR_IO_DEVICESLEFT,
  //! failed to map memory for I/O operation
  KERR_IO_MAPPING,
  //! failed to lock memory for I/O operation
  KERR_IO_LOCKING,
  //! invalid device class 
  /*! this occurs when device policy tries to dynamically
   *  load a driver for a service that has no system.device.*
   *  entry for devices info ...
   */
  KERR_IO_DEVCLASS,

  KERR_IO_UNKNOWN,
  
} ioError;
#endif
