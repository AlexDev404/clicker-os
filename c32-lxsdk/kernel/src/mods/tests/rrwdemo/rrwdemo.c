/* -- slang -- */
/******************************************************************************
 ** Threads testing...                                                       **
 **--------------------------------------------------------------------------**
 ** Builds N new threads which will manipulate a memory structure as readers **
 **
 ** The data structure is virtual and only the read/writer control is of     **
 ** interrest, here. If is automagically built if not detected from KDS      **
 ** ("ksyms.demo.rw.status"). The amount of readers threads to be built is   **
 ** defined in "ksyms.demo.rw.readers".  A default value is used if this     **
 ** symbol doesn't exists   ...                                              **
 **--------------------------------------------------------------------------**
 ** Initial release : pype - 18.06.01                                        **
 ** Last Change : pype - 28.01.04 : notified of thread operations by mrHyde()**
 *****************************************************************************/


#include <api/kernel.api>
#include <api/koshare.api>
#include <sys/global.h>

#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
#include <api/kthread.api>

#include <sys/display.h>
#include <koLib/share.h>
#include <sys/sched.h>
#include <glocals.h>
#include <slang.h>
#include <koLib/monitor.h>



symbols group("ksyms")

     group("demo")
     group("rw")
     import("status") struct rwStatus *rw=NULL;
     import("readers") int nb=15;
     end //rw
     end //demo
     end //ksyms
     end

kThread *threads[20];
void test3() {
  int i;
  kprint("%C readers: .. writers: ..",CON_GOTO(2,18));
  kprint("%C w84read: .. w84wrt : ..",CON_GOTO(2,19));
  while (1) {
	threadShield();
	readProlog(rw);
	kprint("%C%2i",CON_GOTO(12,18),rw->readers);
	kprint("%C%2i%C%2i",CON_GOTO(12,19),rw->okread.cnt,
			    CON_GOTO(24,19),rw->okwrite.cnt);
	for (i=0;i<0x1000;i++) kprint("%Creader %4x",
					CON_GOTO(40,18),kCurrentTask());
	readEpilog(rw);
	threadUnshield();
	kprint("%C%2i",CON_GOTO(12,18),rw->readers);
	kprint("%C%2i%C%2i",CON_GOTO(12,19),rw->okread.cnt,
			    CON_GOTO(24,19),rw->okwrite.cnt);
	for (i=0;i<0x1000;i++) kprint("%Creader %4x",
					CON_GOTO(40,18),kCurrentTask());
  }
}

kStatus init()
{
  int i=-1;
  
  enter(DBINIT,"READ/write demo::init");
  sign("checking ksyms.demo.rw.status...");
  if (!rw) {
    sign("creating!\n");
    if (!(rw=kalloc(KMEM_KERNEL,sizeof(struct rwStatus)))) goto fail;
    rwsInit(rw);
    kdsRegister(NULL,"ksyms.demo.rw.status",KDS_ATOMIC|KDSA_POINTER,
		(kdsValue) {ptr:rw});
    sign("status registered for future use.\n");
  }
  sign("creating readers threads");
  for (i=0;i<nb;i++) {
    if (!(threads[i]=threadCreate(NULL,test3,0,NULL))) goto fail;
    sign(".");
    anykey();
  }
  sign("activating everyone...");
  for (i=0;i<nb;i++) threadActivate(threads[i]);
  log(KLOG_LOG,0,"Rw-demo: %i readers activated.",nb);
  return intleave(SUCCESS);
  
 fail:
  log(KLOG_ERROR,0,"Rw-demo: Something went wrong (%i threads ready)",i);
  sign("killing existing threads");
  for (;i>=0;i--) {
    threadKill(threads[i]->id,HYDE_SYNC);
    sign(".");
  }
  return intleave(FAIL);
}

kStatus reset()
{
  int i;
  hydeContext hc=hydeContextInit();
  log(KLOG_LOG,0,"Rw-demo: closing...");
  for (i=0;i<nb;i++) threadKill(threads[i]->id,&hc);
  log(KLOG_LOG,0,"Rw-demo: wait for threads to die...");
  hydeWaitJobs(&hc);
  log(KLOG_LOG,0,"Rw-demo: all done.");
  hydeContextRelease(&hc);
  return SUCCESS;
}

client("sys.scheduler","default") threadClient;
