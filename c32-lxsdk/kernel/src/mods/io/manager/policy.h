#ifndef __IO_MANAGER_DEVICE_POLICY
#define __DEV_POLICY_CACHED_AVL


typedef unsigned ioDevID;

typedef struct ioDriver {
  ioDevID id;
} ioDriver;

typedef struct ioMessage {
   ioDevID id;
} ioMessage;

#define __DECLARATIONS
#include "polset.h"
#undef  __DECLARATIONS

//! stores and manage ID->(driver, implement) relationship. 
/*! as the KDS framework has no place to give specific data
 *  for a policy, 
 *  -- option 1 : we just enforce the ioPolicy Info will be
 *  available through the 'method[0]' pointer of every server
 *  that registers to the service.
 *  -- option 2 : we won't have a "koList" as the implementation
 *  list but instead the ioPolicyInfo :)
 */
typedef struct ioPolicyInfo {
#ifdef __DEVPOL_VIRTUAL_METHODS
  /*! function used by the servers to add instance of driver to
   *  the service.
   */
  void (addInstance*)(ioPolicyInfo *pol,
		      ioDriver *instance, kdsImplement *srvr);
  void (delInstance*)(ioPolicyInfo *pol, ioDriver instance);
#endif
  //! a tree helping to find the active server for a given device
  koList *implst;
  kSemaphore *lock;
  __PS_DECL;
} ioPolicyInfo;
#endif
