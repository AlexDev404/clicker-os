/* -- slang -- */
/******************************************************************************
 ** Threads testing...                                                       **
 **--------------------------------------------------------------------------**
 ** Builds N new threads which will manipulate a memory structure as writers **
 **
 ** The data structure is virtual and only the read/writer control is of     **
 ** interrest, here. If is automagically built if not detected from KDS      **
 ** ("ksyms.demo.rw.status"). The amount of readers threads to be built is   **
 ** defined in "ksyms.demo.rw.writers".  A default value is used if this     **
 ** symbol doesn't exists   ...                                              **
 **--------------------------------------------------------------------------**
 ** Also a nice demo on how two modules can synchronise themselves using the **
 ** KDS naming system for sharing datas                                      **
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



symbols group("ksyms")
     group("demo")
     group("rw")
     import("status") struct rwStatus *rw=NULL;
     import("writers") int nb=5;
     end //rw
     end //demo
     end //ksyms
     end

kThread *threads[20];

void test4() {
  int i;
  kprint("%C readers: .. writers: ..",CON_GOTO(2,18));
  while (1) {
	threadShield();
	writeProlog(rw);
	kprint("%C%2i",CON_GOTO(24,18),rw->writing);
	kprint("%C%2i%C%2i",CON_GOTO(12,19),rw->okread.cnt,
			    CON_GOTO(24,19),rw->okwrite.cnt);
	for (i=0;i<0x1000;i++) kprint("%Cwriter %4x",
					CON_GOTO(40,19),kCurrentTask());
	writeEpilog(rw);
	threadUnshield();
	kprint("%C%2i",CON_GOTO(24,18),rw->writing);
	kprint("%C%2i%C%2i",CON_GOTO(12,19),rw->okread.cnt,
			    CON_GOTO(24,19),rw->okwrite.cnt);
	for (i=0;i<0x1000;i++) kprint("%Cwriter %4x",
					CON_GOTO(40,19),kCurrentTask());

  }
}


kStatus init()
{
  int i=-1;
  
  enter(DBINIT,"read/WRITE demo::init");
  sign("checking ksyms.demo.rw.status...");
  if (!rw) {
    sign("creating!\n");
    if (!(rw=kalloc(KMEM_KERNEL,sizeof(struct rwStatus)))) goto fail;
    rwsInit(rw);
    kdsRegister(NULL,"ksyms.demo.rw.status",KDS_ATOMIC|KDSA_POINTER,
		(kdsValue) {ptr:rw});
    sign("status registered for future use.\n");
  }
  sign("creating writers threads");
  for (i=0;i<nb;i++) {
    if (!(threads[i]=threadCreate(NULL,test4,0,NULL))) goto fail;
    sign(".");
    anykey();
  }
  sign("activating everyone...");
  for (i=0;i<nb;i++) threadActivate(threads[i]);
  log(KLOG_LOG,0,"rW-demo: %i writers activated.",nb);
  return intleave(SUCCESS);
  
 fail:
  log(KLOG_ERROR,0,"rW-demo: Something went wrong (%i threads ready)",i);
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
