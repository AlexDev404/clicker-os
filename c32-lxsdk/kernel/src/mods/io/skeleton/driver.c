@plugin "client.pl"
using "dev.disk":block as dvc;
#include <policy.h>
#include <api/ioman.sym>

typedef struct skeletonDevice {
  ioDeviceNfo *dev;
  int skelid;
} skeletonDevice;

// any include file you like to have

/**
 *  This pointer remembers the location of the "policy info structure"
 *  of the service, which is necessary to add/delete instances.
 */
ioPolicyInfo *policy_ptr;

/**
 *  This pointer remembers the location of our own implementation
 *  structure, which is necessary to add/delete instaces.
 */
kdsImplement *server_ptr;

server "dev.disk" {
  implements block {
    method read(skeletonDevice *dev, message m) {
      kprint("reading on skeleton block device");
      return KDSE_OK;
    }
    method write(skeletonDevice *dev, message m) {
      kprint("writing on skeleton block device");
      return KDSE_OK;
    }
    method sync(skeletonDevice *dev, message m) {
      kprint("syncing skeleton device");
      return KDSE_OK;
    }
  }
  on wakeup(kdsImplement *imp, ioPolicyInfo *pol) {
    policy_ptr=pol;
    server_ptr=imp;
  }
}

kStatus attachDevice(ioDeviceNfo *dev) 
{
  skeletonDevice *skdev=(void*)kalloc(KMEM_KERNEL,sizeof(skeletonDevice));
  skdev->dev=dev;
  ioAddInstance(policy_ptr, (ioDriver*) skdev, server_ptr);
  return SUCCESS;
}

//! driver control block
/*! this function is returned to the caller of init() and forwared
 *  as the result of modLoad() accordingly to device drivers programming
 *  conventions in Clicker. It can be used by the ioBroker module to
 *  add/remove/list devices to the loaded drivers
 */
ioDriverControl driver={
  attachDevice,
  NULL,
  NULL
};


kStatus init()
{
  // check what you need to check

  return (kStatus) &driver;
}
