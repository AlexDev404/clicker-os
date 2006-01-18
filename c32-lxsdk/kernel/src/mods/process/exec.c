/*************************************************************************
 ** Process Resources management                                        **
 **---------------------------------------------------------------------**
 ** System call for program execution                                   **
 **---------------------------------------------------------------------**
 **---------------------------------------------------------------------**
 ** Initial release : pype - 23.03.02 - stripped out of 'resource.c'    **
 ** Last Change : pype - 02.02.05 - making sure we get PID in return    **
 *************************************************************************/
@plugin "client.pl","symbols.pl"
symbols "process";

client "sys.paging":space as space;
client "sys.files":map as sfs;
client "sys.binterpreter":program as program=KDS_DEFER_LINK;

#include <sys/resource.h>
#include <sys/thread.h>
#include <sys/process.h>
#include <sys/kds.h>

#include <koLib/share.h>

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



/**
 * this will store a item for each program execution request, holding
 * among others the NAME of the program and the FILE IMAGE to that program
 * NOTE : we expect binterpreter to be a SYNCHRONOUS service, and therefore,
 * we will close the file when we'll be done.
 */
kQueue *execQueue;


/*! this is the initialization procedure for the 'exec' system call.
 *  this procedure needs process name and filename which we cannot
 *  convey directly to parameters of pgspaceCreate(), so we simply
 *  push them in a queue *before* we call pgspaceCreate() and retrieve
 *  them here...
 */
kStatus execHelper(struct kMsg *m)
{
  kProcess *newProc=NULL;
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
    sfsFileImage *img=NULL;
    getSysGlocals()->thread->pnfo=newProc;
    img=sfsOpen(msg.data[0]);
    if (!img) errlog(KLOG_WARNING,0,"oops. couldn't open %s for execution\n",msg.data[0]);
    sign("done (%s -> %x)\n",msg.data[0],img);
    anykey();
    log(KLOG_DEBUG,0,"asking binterpreter(%x) to start the program\n",programClient);

    programInit(img);
    anykey();
    sfsClose(img);
  } else {
    log(KLOG_LOG,0,"Failed to create new process :(");
  }

  sign("all done\n");
  anykey();
  return intleave(newProc?newProc->pid:FAIL);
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
  kStatus ok;
  char *kname;
  struct kMsg msg;
  char* name=(char*)userAddress(0,KPARAM1(p),KPARAM2(p),0);

  enter(DBSCALL|DBFILE,"process:exec()");


  if (KPARAM2(p)>256 || name[KPARAM2(p)-1]!=0)
	errlog(KLOG_ERROR,KERR_PARAM,"bad filename");
  sign("now opening program file %s",name);
  anykey();
  
  /*
    img=sfsOpen(name);
    if (!(kimg=kalloc(KMEM_KERNEL,sizeof(sfsFileImage))))
    errlog(KLOG_SEVERE,KERR_NOMEM,"can't copy file descriptor");
    *kimg=*img;
    kfree(img);
  */
  /*  if (!(kname=kalloc(KMEM_KERNEL,strlen(name)+1)))
      errlog(KLOG_SEVERE,KERR_NOMEM,"cannot copy filename");
      strcpy(kname,name);
  */
  sign("preparing EXECUTOR message");
  msg.data[0]=kalloc(KMEM_KERNEL,KPARAM2(p));
  memcpy(msg.data[0],name,KPARAM2(p));
  //  msg.data[1]=kname;
  sign("<%x %x>\n",msg.data[0],msg.data[1]);
  anykey();
  
  /* X_x broken code ... you might have race between kmsgPut and spaceCreate.
   *  leading to bad queue item retrieved for a new process :(
   */
  kmsgPut(execQueue,&msg,NULL);
  sign("ready to create new process...\n");
  anykey();
  ok=spaceCreate(PG_CLEANSPACE|PG_WAIT_NEW_SPACE,execHelper);

  return intleave(ok);
}

/**
 * prepare usage of EXEC system call.
 */
kStatus execDoInit() {
  execQueue=kmsgNew(1,NULL,0);
  return (execQueue!=NULL);
}

