/*********************************************************************
 ** Support logic for KdsDomains.                                   **
 **-----------------------------------------------------------------**
 **
 ********************************************************************/

#include <sys/global.h>
#include <sys/naming.h>
#include <sys/thread.h>
#include <sys/kalloc.h>
#include <sys/ports.h>

enum domain_protocol {
  REMOTE_LOOKUP, // ask for the execution of a 'lookup' command
  REMOTE_NO_VALUE,      // no such thing here.
  REMOTE_ATOMIC_VALUE,  // lookup replies with an atomic value
  REMOTE_FLAT_VALUE,    // lookup replies with an importable pointer
};


//! check if the given namer stands in a locally-accessible domain.
kStatus kdsCheckDomain(kdsNamer *namer)
{
  return !namer->dom->owner || namer->dom->owner==getSysGlocals()->thread->pnfo;
}

kdsValue kdsRemoteLookup(kdsDomain *to, char *path, byte *type)
{
  char *kpath;
  kdsValue ret;
  if ((void*)path<a2l(0x400000)) {
    kpath=kalloc(KMEM_KERNEL,strlen(path)+1);
    memcpy(kpath,path,strlen(path)+1);
  } else {
    kpath=path;
  }

  {
    struct _Msg query={
      code: REMOTE_LOOKUP,
      data: {kpath},
    }, reply;

    kpSwap(to->xchg,&query, NIL_KPORT, &reply);
    switch(reply.code&0xfff) {
    case REMOTE_NO_VALUE:
      *type=KDS_INVALID|KDS_REMOTE;
      ret.i=0;
      break;
    case REMOTE_ATOMIC_VALUE:
      *type=KDS_ATOMIC|KDS_REMOTE|reply.data[0];
      ret.i=reply.data[1];
      break;
    case REMOTE_FLAT_VALUE:
      *type=KDS_REMOTE|reply.data[0];
      log(KLOG_DEBUG,0,"cannot handle flat value %x:%x so far",
	  reply.code&0xfffff000,reply.data[1]);
      ret.str="<remote>";
      break;
    }
  }
  if (kpath!=path) kfree(kpath);
}

