/* -- slang -- */
/*******************************************************************
 ** Execution Environment subsystem bootstrapper                  **
 **                                                               **
 **---------------------------------------------------------------**
 ** Provides: -nothing-                                           **
 ** Do : creates a new process (using services from eecore) and   **
 **   loads the binary interpreter in the newly loaded environment**
 **   The Dynload module should also be loaded in that new addr.  **
 **   space, so that requiring new resource class or memory class **
 **   will behave correctly.                                      **
 **---------------------------------------------------------------**
 ** Initial release : pype@06.08.03                               **
 ** Last Change : none                                            **
 ** Last Update : none                                            **
 ******************************************************************/

#define __SYS__PAGING_SPACE_PREFIX(x) pgSpace##x
#define __SYS__PAGING_CLUSTER_PREFIX(x) pgCluster##x

#include <api/kernel.api>
#include <api/process.sym>
#include <sys/global.h>
#include <api/memory.api>
#include <api/process.h>
#include <mem/blocman.h>
#include <sys/events.h>
#include <slang.h>


client("sys.paging","spaces") pgSpaceClient;
client("sys.paging","cluster") pgClusterClient;
eId initCompleted;

 
static kStatus _setup(struct kMsg* msg) 
{
  kStatus ok=FAIL;
  kProcess* newProcess=NULL;
  moClass *envClass=NULL;
  moObject *envHeap=NULL;

  enter(DBINIT,"eeinit::init");

  newProcess=procCreate(NULL,"C32EE root",KPROC_SERVER);
  envClass=moFindClass(id('E','N','V','-'));
  
  if (newProcess && envClass) {
    pgCluster* clstr=NULL;
    struct bmInit bis;

    getSysGlocals()->thread->pnfo=newProcess;
    sign("got pid=%i",newProcess->pid);
    
    if (( clstr=pgCluster_new(envClass) )) {
      sign("using cluster %x built for memory class %x",clstr,envClass);
      bis=(struct bmInit){
	base: pgCluster_get(clstr,0x01000000),
	size: 0x01000000,
	bm: NULL,
	import:NULL
      };

      sign("cluster allocated from %x",bis.base);
      
      if (bis.base!=-1) {
	envClass->new(envClass, &bis);
	ok=SUCCESS;
      }
    }    
    
  }
  

  // send a 'completion' notification.
  eSend(&sysProcess,initCompleted,ok,(dword)newProcess);

  return intleave(ok);
}


kStatus init() 
{
  dword reply[2];

  enter(DBINIT,"eeinit::init");
  log(KLOG_LOG,0,"** setting up native execution environment **");

  initCompleted=eCUSTOM(getSysGlocals()->thread->id,
			getSysGlocals()->thread->events.UID);
  
  sign("assigned event %x for completion notification",initCompleted);
  anykey();
  eBlock(initCompleted, initCompleted);
  if (pgSpace_new(PG_CLEANSPACE,_setup)) {
    sign("new creation message sent. now waiting for completion.\n");
    anykey();
    if (eWait(initCompleted, initCompleted, reply)==initCompleted) {
      
    }
  } else eBlock(0,0);
  
  leave();
}

service("sys.paging","default")
     interface("spaces",{"new","kill","search"});
end
