#ifndef __IO_MANAGER_DEVICE_POLICY
#define __IO_MANAGER_DEVICE_POLICY

//#define DEVPOL_CACHED_AVL
#define DEVPOL_ARRAYS

typedef struct ioDriver {
  ioDevID id;
} ioDriver;

typedef struct ioMessage {
  ioDevID id;
} ioMessage;

#define DBIOSTORE DBIO

#ifdef DEVPOL_CACHED_AVL
#include <koLib/setavl.h>

#define POLICY_CACHE_SIZE 4

struct ioPolicyEntry {
   avlNode *pointers;
   ioDevID id;
   kdsImplement *imp;
   ioDriver *drv;
};

#define __PS_DECL\
   avlTree *tree;\
   struct ioPolicyEntry *cache[POLICY_CACHE_SIZE]
#else
#ifdef DEVPOL_ARRAYS
#include <koLib/krefs.h>

struct ioPolicyEntry {
  ioDevID id;
  kdsImplement *imp;
  ioDriver *drv;
  struct ioPolicyEntry *backup;
};

#define __PS_DECL\
  kRefTable tbl;  

#else
#error "no policy implementation selected."
#endif
#endif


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
#ifdef DEVPOL_VIRTUAL_METHODS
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


kdspSendMsgFct _devSendMsg;
kdspInsertFct _devInsert;
kdspRemoveFct _devRemove;
kdspSelectFct _devSelect;

//! interface that 'wakeup' and 'sleep' should implement.
/*! for drivers services, the 'wakeup' method *must* be implemented, because
 *  it's how server will have the opportunity to inform the policy about
 *  what device they support.
 */
typedef void (ioPolicyCallback)(kdsImplement*, ioPolicyInfo*);


char* ioPrintFeatures(ioFeature* list);
kStatus ioAddInstance(ioPolicyInfo *pol, ioDriver *instance, kdsImplement *srv);
kStatus ioDelInstance(ioPolicyInfo *pol, ioDriver *instance);
#endif
