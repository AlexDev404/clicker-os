/* -- slang -- */
/*************************************************************************
 ** Process Resources management                                        **
 **---------------------------------------------------------------------**
 ** System call for program execution                                   **
 **---------------------------------------------------------------------**
 **---------------------------------------------------------------------**
 ** Initial release : pype - 23.03.02 - stripped out of 'resource.c'    **
 *************************************************************************/
#include <api/kernel.api>
//#define __IMPLEMENTS_PROCESS
#include <sys/global.h>


#include <api/kpaging.api>

#include <sys/resource.h>
#include <sys/thread.h>
#include <sys/process.h>
#include <sys/kds.h>
#define __NO_SYMBOLS__
#include <api/process.api>
#undef __NO_SYMBOLS__
#include <api/sfs.h>
#include <koLib/share.h>

#include <slang.h>

kProcess* procCreate(struct pgSpace*,char *name,kProcFlags flgs);
void procKill(struct kProcess*, procKillLastChanceFct *lc);

/*! \defgroup modprocess modules.process
 *  Adds support for user-level process and multiple address spaces to
 *  the microkernel. This module should be loaded before any user-level
 *  environment model is started.
 */

/*! \addtogroup modprocess
 * @{
 */

void* userAddress(word selector, dword target, int size, int writable);
/*
symbols
import("ksyms.userAddress") userAddressFct* userAddress;
end
*/
client("sys.paging","spaces") spaceClient;
client("sys.files","map") sys_filesClient;


/**
 * this will store a item for each program execution request, holding
 * among others the NAME of the program and the FILE IMAGE to that program
 * NOTE : we expect binterpreter to be a SYNCHRONOUS service, and therefore,
 * we will close the file when we'll be done.
 */
kQueue *execQueue;

kdsService *binterpreterSvc=NULL;



void execHelper(struct kMsg *m)
{
  kProcess *newProc=NULL;
  kThread *t;
  struct kMsg msg;

  enter(DBSCALL,"process::exec::helper");
  log(KLOG_DEBUG,0,"new address space ready, descriptor=%x",pgCurrSpace());

  sign("reading exec parameters...");
  anykey();
  kmsgGet(execQueue,&msg,NULL);
  sign("<%x %x>\n",msg.data[0],msg.data[1]);

  sign("defining process %s...",msg.data[0]);
  sign("(procCreate @ %x",procCreate);
  anykey();
  newProc=procCreate(NULL,msg.data[0],KPROC_USER);
  sign("%x",newProc);
  if (newProc) {
    getSysGlocals()->thread->pnfo=newProc;
    sign("done\n");
    anykey();
    log(KLOG_DEBUG,0,"asking binterpreter(%x) to start the program\n");
    kdsSend(binterpreterSvc,"program:init",msg.data[1]);
    anykey();
    sfsClose(msg.data[1]);
  } else {
    log(KLOG_LOG,0,"Failed to create new process :(");
  }

  sign("all done\n");
  leave();
}


/** get a file program name in KPARAM1 (pointer) & KPARAM2 (size),
 * read that file out and then give it to the appropriated binterpreter.
 * NOTE : the size is expected to include "\0" terminator.
 * NOTE : because we're crossing address space between the execution of
 *   _execCall() and execHelper(), we have to copy the file image returned
 *   by sfsOpen() into kernel area (sfsOpen uses KMEM_USER memory :)
 * NOTE : only the fileimage DESCRIPTOR is copied, the image datas are 
 *   expected to be in microkernel (or any other shared)
 */
int _execCall(kResource *res, kresParams *p)
{
  sfsFileImage *img,*kimg;
  struct pgSNMsg mm={PG_CLEANSPACE,execHelper};
  struct kMsg msg;
  char* name=(char*)userAddress(0,KPARAM1(p),KPARAM2(p),0);
  int size;

  enter(DBSCALL|DBFILE,"process:exec()");


  if (KPARAM2(p)>256 || name[KPARAM2(p)-1]!=0)
	errlog(KLOG_ERROR,KERR_PARAM,"bad filename");
  sign("now opening program file %s",name);
  anykey();
  img=sfsOpen(name,&size);
  if (!(kimg=kalloc(KMEM_KERNEL,sizeof(sfsFileImage))))
	errlog(KLOG_SEVERE,KERR_NOMEM,"can't copy file descriptor");
  *kimg=*img;
  kfree(img);

  sign("looking for a binterpreter service...\n");
  if (!binterpreterSvc)
	binterpreterSvc=(kdsService*)(kdsLookup(NULL,
		"services.sys.binterpreter",NULL).ptr);
  if (!binterpreterSvc)
	errlog(KLOG_ERROR,KERR_NOENT,
		"No binary interpreter service provider");

  sign("preparing EXECUTOR message");
  msg.data[0]=kalloc(KMEM_KERNEL,KPARAM2(p));
  memcpy(msg.data[0],name,KPARAM2(p));
  msg.data[1]=kimg;
  sign("<%x %x>\n",msg.data[0],msg.data[1]);
  anykey();
  kmsgPut(execQueue,&msg,NULL);
  sign("ready to create new process...\n");
  anykey();
  return intleave(kdsInvoque(spaceClient,1,&mm));
}

/**
 * prepare usage of EXEC system call.
 */
kStatus execDoInit() {
  execQueue=kmsgNew(1,NULL,0);
  return (execQueue!=NULL);
}

