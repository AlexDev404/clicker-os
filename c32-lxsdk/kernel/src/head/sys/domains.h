#ifndef __KDS_DOMAINS_H
#define __KDS_DOMAINS_H

#include <sys/naming.h>
#include <koLib/sets.h>
#include <sys/ports.h>
#include <koLib/mempool.h>
#include <mem/import.moh>

enum kdsDomainPreferences {
  KDOMAIN_DEFAULT=0,
  KDOMAIN_SETOWNER=1,   //!< preferences.owner should be used
  KDOMAIN_SETSTORAGE=2, //!< preferences.vset, reverse and sizeup should be used
  KDOMAIN_SETALLOC=4,  //!< preferences.alloc&free should be used
  KDOMAIN_CREATEHEAP=8, //!< create your own dedicated heap & set alloc&free to use it.
};

//! rules for a namespace domain.
typedef struct kdsDomain {
  char *name; //!< a symbolic name for identification purposes.
  struct kThread *owner; //!< the process that contains the domain.
  /*!< owner is NULL for domains located in microkernel area.
   */
  kPort xchg; //!< the port.
  
  struct kdsNamer* root; //!< the root namer for this domain.
  vset_class *vset; //!< the preference for storage classes
  vset_class *reverse; //!< the preference for reverse index 
  
  int (*sizeup)(int); //!< the size-increaser to be given to VSETs.
  kPool pool;        //!< if needed by alloc & free ...
  struct kdsNamer *interner; //!< place where strings are interned.
} kdsDomain;

#define kdsAlloc(dom, size) kNew(&(dom)->pool,size)
#define kdsFree(dom, ptr) kDel(&(dom)->pool, ptr)


void kimportRelease(moImportObject *it, void* mapping, 
			   mmPages_t nbpages);
void* kimportMap(moImportObject *it, mmAddr_t remote, 
			unsigned from, mmPages_t nbpages);
void* kimportXmap(moImportObject *it, mmAddr_t remote, 
			unsigned from, mmPages_t nbpages,pgAttributes attr);
#endif
