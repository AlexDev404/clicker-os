/* -- slang -- */
/***
 * PAger 2 test module.
 * This is quite a high-level one, using services internally to
 * interface backend and front end. A nice programming tutorial, indeed.
 * We assume the "services.shower" service will have one interface for
 * each registered info shower, having the same name for both shower pannel
 * and backend server avoiding the risk of names collisions
 *-------------------------------------------------------------------------
 * Initial Release : pype - somewhere around aug. '01
 * Last changes:
 *  25.06.02 - pype - we now need a call to procSetClass().
 */
#define __MODULE__
#define __OWN_CELL_PROVIDER__
#include <sys/global.h>
#include <sys/display.h>
#include <sys/showinfo.h>
#include <sys/thread.h>
#include <usemod.h>
#include <api/process.h>
#include <mem/pager2.h>
#include <api/paging.h>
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
method("spaceCLONE") spaceTest3(void*,void*);
method("spaceDTOR") spaceTest2(void*,void*);
end
end

typedef int (scpyfct)(char*,char*);
typedef int (pgtblfct)(union pgEntry *,struct pgTableNfo*);

// get back the symbols we need out of the kernel
symbols
     import("koLib.string.strcpy") scpyfct* strcpy;
     import("ksyms.pgVirtualCopyTable") pgtblfct* pgVirtualCopyTable;
     import("koLib.misc.listCellProvider") struct cmControl* kolistCellProvider;
end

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
  if (!(pannel=nfoRegister("pager2test",display)))
    return intleave(FAIL);
  if (!(tester=(kdsService*)kdsLookup(NULL,"services.showers",NULL).ptr))
    errlog(KLOG_ERROR,KERR_NOENT,"cannot retrieve pager service");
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
	"pageFrameViewer","virtualCopyTable","spaceCTOR","spaceCLONE",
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
	"it in the descriptor tables pannel (ALT+F8) so that the page debug\0"
	"moves to this new address space.\0\n",
/* spaceCLONE */
	"Creates a copy of the system space. A dummy thread is created as\0"
	"in the previous test case.\0\n",
/* spaceDTOR */
	"Creates a process running no thread and then kill it.\0\n"
};



/************
** SERVER METHODS
** these are all the "true" tests.
*************/

client("sys.paging","frameViewer") frameViewerClient;

kError pfvTest(void*s, void*m)
{
  koList *params;
  int i;

  enter(DBMISC,"pageFrameViewer::test");
  sign("single page:\n");
  if (!pgMap(1,0)) return intleave(PFV_FAIL);
  sign("multi pages\n");
  if (!pgMap(65536/PG_SIZE,((dword)l2a(0)/PG_SIZE))) 
    return intleave(PFV_FAIL);
  
  for (i=0;i<64;i+=4)
    params=lCons((void*)i,params);
  sign("list of pages\n");
  if (!pgMapList(params)) return intleave(PFV_FAIL);
  lDiscard(params);
  return intleave(KERR_OK);
}

struct moClass fakeMoClass={
  id:{name:"COW!"},
  flags:MO_KERNEL|MO_DELEGATEZERO|MO_DELEGATECOPY|MO_CLONE_NEVER
};


kError cowTest(void*s,void*m)
{
  pgSpace *curr;
  int idx;
  
  enter(DBMISC,"copy-on-write::test");
  curr=pgCurrSpace();
  sign("retrieving current address space... %x\n",curr);
  if (!(idx=pgNewTable(curr,&fakeMoClass))) return intleave(COW_FAIL_NOTABLE);
  sign("allocating a new table... %x",idx);
  // il faudrait rendre la page physique de [idx] avant !!
  curr->directory[idx]=curr->directory[2];
  curr->infos[idx]=curr->infos[2];
  pgFlushTlbs();
  sign("performing the virtual copy...");
  pgVirtualCopyTable(curr->directory+idx,curr->infos+idx);
  sign("done.\n");
  anykey();
/*
  sign("writing test to the new table");
  {
    char* target;
    dword target_addr=idx<<22;
    int i,j;
    target=(char*)a2l((void*)target_addr);

    for (j=0;j<16;j++) {
      for (i=0;i<128;i++)
	target[i]='P';
      target+=4096;
      sign(".");
    }
    sign("done\n");
  }
  sign("kallocating a new bloc");
  {
    char *target=(char*)kalloc(KMEM_USER,65536);
    int i;
    for (i=0;i<65536;i++,target++) {
      *target=i%256;
    }
  }
  sign("all done\n");
*/
  return intleave(KERR_OK);
}


/*/ if the address space creation succeeded, the "nope" function will run
 * in a new thread, scrolling the "new space demonstration" on the screen.
 */
client("sys.paging","spaces") spaceClient;
int row=0;
void nope()
{
  static char* text=" New space demonstration ";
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


kStatus st1init(struct kMsg *m)
{
  kProcess *newProc;
  kThread *t;
  enter(DBMISC,"newspace test init");
  log(KLOG_LOG,0,"new address space ready, descriptor=%x",pgCurrSpace());

  newProc=procCreate(NULL,"spaceCtor demo",KPROC_SERVER);
  procSetClass(newProc,&testProgramClass);
  sign("new process descriptor created\n");
  t=threadCreate(newProc,nope,0,NULL);
  sign("default thread created\n");
  anykey();
  if (t) threadActivate(t);
  return intleave(SUCCESS);
}


spaceTest(void*s,void*m)
{
  struct pgSNMsg mm={PG_CLEANSPACE,st1init};

  enter(DBMISC,"space::testCleanCTOR");

  kdsInvoque(spaceClient,1,&mm);

  return intleave(KERR_OK);
}


/**
 * the init function for space killing. We will create a new process
 * and then store it's address in a global (microkernel) var so that
 * the requester now it can start destroying it :)
 */
kStatus st2init(struct kMsg *m)
{
  sign("now creating an empty (no thread) process");
  tokill=procCreate(NULL,"spaceDTOR demo",KPROC_SERVER);
  log(KLOG_LOG,0,"process creation completed. kProcess @ %x",tokill);
  ksemSignal(readyToKill);
}

kStatus st2killer(kProcess *proc)
{
  log(KLOG_LOG,0,"Yeah ... killing process %x! niark niark :-D",
	proc);
  return SUCCESS;
}

spaceTest2(void*s,void*m)
{
  struct pgSNMsg mn={PG_CLEANSPACE,st2init};
  struct pgSKMsg mk={lastchance:st2killer};
  enter(DBMISC,"space::testDTOR");

  sign("now creating the address space...\n");
  anykey();
  kdsInvoque(spaceClient,1,&mn);

  sign("waiting for completion...\n");
  ksemWait(readyToKill);

  sign("now killing it (%x):-D...\n",tokill);
  log(KLOG_LOG,0,"asking to kill %x",tokill);
  anykey();
  mk.process=tokill;
  mk.pid=tokill->pid;
  kdsInvoque(spaceClient,2,&mk);

  sign("now return to sleep state\n");
  anykey();
  leave();

}

spaceTest3(void*s,void*m){}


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

  printbox(con,0,2,80,22,*pBigBox);
  printhline(con,0,11,80,199,182,196);
  for (i=0;i<TEST_CASES;i++)
    kprintc(con,"%C%C%s",CON_GOTO(2,i+3),
	    CON_COLOR((selected==i)?WHITE:LGREY,BLACK),
	    testsNames[i]);
  for (text=testsInfos[selected],i=0;text && *text!='\n';
	text+=strlen(text)+1,i++)
  kprintc(con,"%C%s",CON_GOTO(2,12+i),text);
  printhline(con,0,21,80,199,182,196);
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
		      "spaceCTOR","spaceCLONE","spaceDTOR"});

end
