/* -- slang -- */
/****************************************************************************
 * PAger 2 test module.                                                    **
 *-------------------------------------------------------------------------**
 * This is quite a high-level one, using services internally to            **
 * interface backend and front end. A nice programming tutorial, indeed.   **
 * We assume the "services.shower" service will have one interface for     **
 * each registered info shower, having the same name for both shower pannel**
 * and backend server avoiding the risk of names collisions                **
 *-------------------------------------------------------------------------**
 * Initial Release : pype - somewhere around aug. '01                      **
 * Last changes:                                                           **
 *  25.06.02 - pype - we now need a call to procSetClass().                **
 *  24.04.04 - pype - moved to api/display.api                             **
 ****************************************************************************/

//#define __OWN_CELL_PROVIDER__

#define __SYS__PAGING_FRAMEVIEWER_PREFIX(x) pfv##x
#define __SYS__SHOWINFO_BASIC_PREFIX(x) nfo##x
#define __SYS__PAGING_SPACE_PREFIX(x) pgs##x
#define __DISPLAY_BOX_PREFIX(x) print##x

#include <api/kernel.api>
#include <sys/global.h>
#include <sys/display.h>
#include <sys/showinfo.h>

#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
#include <api/kthread.api>
#include <api/display.api>
#include <api/kpaging.api>

#ifndef __NO_PROCESS__
#define __SYS__PROCESS_PIDTABLE_PREFIX(x) pid##x
#include <api/process.api>
#include <mem/pgareas.h>
#endif

#include <slang.h>

typedef enum localErrors { PFV_FAIL=257,  COW_FAIL_NOTABLE,  CTOR_FAIL,  DTOR_FAIL} localErrors;

/***************
** GENERAL MODULE DEFINITIONS
****************/

#define TEST_CASES 5

server("pager2","showers")
_thread_("kernal") myThread;
_queue_("default") myQueue;

// this is our test-server. Functions will be called to start tests.
implements("p2-check")
method("pageFrameViewer") pfvTest(void *,void*);
method("virtualCopyTable") cowTest(void*, void*);
method("spaceCTOR") spaceTest(void*,void*);
method("procCreate") spaceTest3(void*,void*);
method("spaceDTOR") spaceTest2(void*,void*);
end
end

client("display","box") printClient;
client("sys.showinfo","basic") nfoClient;
client("sys.scheduler","default") threadClient;
client("sys.paging","space") pgsClient;
client("sys.paging","frameViewer") pfvClient;



typedef int (pgtblfct)(union pgEntry *,struct pgTableNfo*);


int pannel;

nfoDisplayCallback display;
kdsService *tester;

//! a little semaphore to know when the process is ready.
/*! we need this because just while(!tokill); does not
 *  re-read the value again (and i got a warning when trying
 *  to use volatile keyword)
 */
kSemaphore *readyToKill;
kProcess *tokill=NULL;

// note that we must avoid cyclic definition, so we can't use a "client"
// instead, we recover the service and will use "send"s
kStatus init()
{
  enter(DBINIT,"pager2::test");
  readyToKill=ksemNew(0);
  sign("* semaphore %x created\n",readyToKill);anykey();
  if (!(pannel=nfoRegister("pager2test",display)))
    return intleave(FAIL);
  sign("* panel %i registered\n",pannel); anykey();
  if (!(tester=(kdsService*)kdsLookup(NULL,"services.showers",NULL).ptr))
    errlog(KLOG_ERROR,KERR_NOENT,"cannot retrieve showers service");
  sign("* service %x located\n",tester); anykey();
  return intleave(SUCCESS);
}

void reset()
{
  enter(DBINIT,"pager2::~test");
  nfoUnregister("pager2test",pannel);
  leave();
}

// those names will be used to send messages to our backend "server"
char *testsNames[]={
  "pageFrameViewer","virtualCopyTable","spaceCTOR","procCreate",
  "spaceDTOR"
};

char *testsInfos[]={
/* pageFrameViewer */
  "Creates aliases into the PFV! table to pages holded in the\0"
  "microkernel system pages. 3 aliases will be defined:\0"
  "- a single-page alias to the frame 0 (realmode interrupts)\0"
  "- a contiguous alias to the first 64K of the kernel\0"
  "- an alias made of every 4th pages in the first 64K of memory\0"
  "  (x : x<65536 && (x mod 4)=0), created as a exhaustive list.\0\n",

/* virtualCopyTable */
  "Duplicates - using the copy-on-write technique - the page table\0"
  "used by the private heap. The handler test is not yet possible \0"
  "while the page fault on write will only occur if the write access\0"
  "is performed by a USER level thread :(\0\n",

/* spaceCTOR */
  "Creates a new address space from scratch (using the PG_CLEANSPACE\0"
  "flag) and starts a dummy thread (just sends a report to the log,\0"
  "then suspends). This dummy thread is intended to let user select\0"
  "it so that the page debug moves to this new address space.\0\n",
/* procCreate */
  "Creates a new address space from scratch and create a demonstration\0"
  "process running a thread that will animate <=> <=> [-()-] <=> <=> \0"
  "on the default console (Shift+F1)\0\n",
  /* spaceCLONE 
     "Creates a copy of the system space. A dummy thread is created as\0"
     "in the previous test case.\0\n",
  */
  /* spaceDTOR */
  "Creates a process running no thread and then kill it.\0\n",
  /* ruler
  "0----+----1----+----2----+----3----+----4----+----5----+----6----+----|"
  */
};



/************
** SERVER METHODS
** these are all the "true" tests.
*************/


kError pfvTest(void*s, void*m)
{
  enter(DBMISC,"pageFrameViewer::test");
  sign("single page:\n");
  if (!pfvMap(0)) return intleave(PFV_FAIL);
  return intleave(KDSE_OK);
}


kError cowTest(void*s,void*m)
{
  return KERR_NOTYET;
}


kStatus st1init(struct kMsg *m)
{
  enter(DBMISC,"newspace test init");
  log(KLOG_LOG,0,"^_^ new address space ready, descriptor=%x",pgCurrSpace());
  return intleave(SUCCESS);
}


/*
 *  this is the "init" function for the new spaces. It just log a few
 * infos and then create a new thread running "nope"
 */
struct kProcessClass testProgramClass = {
  flags: KPROC_KERNAL,
  ldt_size: 0,
  kres_size: 0,
  max_threads:1,
};


int row=0;
void st3thread()
{
  static char* text=" <=> <=> [-()-] <=> <=> ";
  int i=0,j=1;
  int r=row++;
  log(KLOG_LOG,0,"new thread in new space ready, descriptor=%x",pgCurrSpace());
  for(;;) {

    kprint("%C%s",CON_GOTO(i,r),text);
    i=i+j;
    if (i==-1) {i=1;j=-j;}
    if (i+strlen(text)>80) {i-=2;j=-j;}
    threadResched();
  }
}

kStatus st3init(struct kMsg *m)
{
  kProcess *proc=NULL;
  kThread *thr=NULL;
  enter(DBMISC,"proccreate test init");
  //  skiplevel=-1;
  log(KLOG_LOG,0,"O_O new address space ready. building process.");
  sign("creating process ...");
  anykey();
  proc=procCreate(pgCurrSpace(),"testp2:procCreate",
		  KPROC_KERNAL|KPROC_DONTKEEPZOMBIES);
  sign("%x\n",proc);
  if (!proc) errlog(KLOG_LOG,0,">_< process creation failed.");
  sign("setting class %x\n");
  anykey();
  procSetClass(proc,&testProgramClass);
  
  sign("creating thread ...");  
  anykey();
  thr=threadCreate(proc, st3thread,KT_NONE,NULL);
  sign("%x\n",thr);
  if (!thr) errlog(KLOG_LOG,0,">_< demonstration thread failed.");
  sign("activating thread ...");
  anykey();
  if (threadActivate(thr)!=KDSE_OK)
     log(KLOG_LOG,0,"^_^ demonstration thread started.");
  else errlog(KLOG_LOG,0,"/_\\ cannot start created thread (%i).",errno);
  return intleave(SUCCESS);
}

client("sys.process","pidTable") pidClient;

kStatus spaceTest(void*s,void*m)
{
  enter(DBMISC,"space::testCleanCTOR");

  log(KLOG_LOG,0,"trying to create a new clean space using %x",pgsClient);
  pgsCreate(PG_CLEANSPACE|PG_WAIT_NEW_SPACE,st1init);

  return intleave(KERR_OK);
}

kStatus spaceTest3(void*s,void*m)
{
  enter(DBMISC,"space::testCleanCTOR");

  log(KLOG_LOG,0,"trying to create a new clean space using %x",pgsClient);
  pgsCreate(PG_CLEANSPACE|PG_WAIT_NEW_SPACE,st3init);

  return intleave(KERR_OK);
}



kStatus spaceTest2(void *s, void *m)
{
  return KERR_NOTYET;
}


/*********************
** USER INTERFACE
**********************/

#include "../../modman/messages.c"

char *errormsg[]={
	"not enough memory",
	"no such object",
	"invalid parameter",
	"access denied: no more buffers",
	NULL
};

int selected=0;


// these functions are the front-end, using SHOWINFO interface.
void justDisplay(console *con)
{
  int i;
  char *text;

  printBox(con,0,2,80,22,bigBox);
  printHline(con,0,11,80,199,182,196);
  for (i=0;i<TEST_CASES;i++)
    kprintc(con,"%C%C%s",CON_GOTO(2,i+3),
	    CON_COLOR((selected==i)?WHITE:LGREY,BLACK),
	    testsNames[i]);
  for (text=testsInfos[selected],i=0;text && *text!='\n';
	text+=strlen(text)+1,i++)
  kprintc(con,"%C%C%s",CON_COLOR(LGREY,BLACK),CON_GOTO(8,12+i),text);
  printHline(con,0,21,80,199,182,196);
  kprintc(con,"%C press enter to launch a test, arrows to select",CON_GOTO(2,22));

}

void move(console *con, char k)
{
  if (k==sc(MVUP)) selected--;
  else selected++;
  selected=selected%TEST_CASES;
  justDisplay(con);
}


// ahah. Here we have an interresting function.
/* we just recover the current selection of test case and create a 
 * message code by catting it's name with the interface name.
 * then, we send the message :)
 */
void launch(console *con, char k)
{
  char buffer[64];
  int err;

  enter(DBMISC|DBNFO|DBINT,"testpager2::launch");
  strcpy(buffer,"p2-check:");
  strcpy(buffer+9,testsNames[selected]);
  kprintc(con,"%C testing ...                                   ",CON_GOTO(2,22));

  err=kdsSend(tester,buffer,NULL);

  switch(err){
  case KERR_OK:
	kprintc(con,"%C test successful",CON_GOTO(2,22));
	break;
  case KDSE_METHODSCOUNT ... KDSE_NOIMP:
	kprintc(con,"%C kds error %i : %s",CON_GOTO(2,22),err,
		loadfailmsg[err-KERR_MODUNKNOWN]);
	break;
  case KERR_NOMEM ... KERR_SYMDUP:
	kprintc(con,"%C error %i : %s",CON_GOTO(2,22),err,errormsg[err-1]);
	break;
  case PFV_FAIL:
	kprintc(con,"%C page frame viewer test failed",CON_GOTO(2,22));
	break;
  case COW_FAIL_NOTABLE:
	kprintc(con,"%C no page table found",CON_GOTO(2,22));
	break;
  default:
	kprintc(con,"%C unknown error",CON_GOTO(2,22));
	break;
  }
  leave();
}

void display(console *con)
{

  justDisplay(con);
  nfoSetAction(sc(MVUP),move);
  nfoSetAction(sc(MVDN),move);
  nfoSetAction(sc(ENTER),launch);
}

service("showers","default")
interface("p2-check",{"pageFrameViewer","virtualCopyTable",
		      "spaceCTOR","procCreate","spaceDTOR"});

end
service("sys.showinfo","default")
     interface("basic",{"register","setAction","unregister","test"});
end
