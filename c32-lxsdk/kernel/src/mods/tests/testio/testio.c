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

#define __TIMING_WAKEUP_PREFIX(x) ti##x
#include <sys/global.h>
#include <api/kernel.api>
#include <api/shower.h>
#include <api/iobasics.api>
#include <sys/display.h>
#include <sys/showinfo.h>
#include <sys/thread.h>
#include <sys/eclass.h>
#include <slang.h>


typedef enum localErrors { PFV_FAIL=257,  COW_FAIL_NOTABLE,  CTOR_FAIL,  DTOR_FAIL} localErrors;

/***************
** GENERAL MODULE DEFINITIONS
****************/

#define TEST_CASES 2

server("iotest","showers")
_thread_("self-owned") myThread;
_queue_("default") myQueue;

// this is our test-server. Functions will be called to start tests.
implements("io-check")
method("timeout") timeTest(void*,void*);
method("timeburst") timeBurstTest(void*,void*);
end
end

int pannel;

nfoDisplayCallback display;
kdsService *tester;

client("timing","wakeup") tiClient;
client("display","box") boxClient;
client("sys.showinfo","basic") nfoClient;


// note that we must avoid cyclic definition, so we can't use a "client"
// instead, we recover the service and will use "send"s
kStatus init()
{
  enter(DBINIT,"io::test");
  sign("registering display pannel\n");
  if (!(pannel=nfoRegister("iotest",display)))
    return intleave(FAIL);
  sign("looking up showers service\n");
  if (!(tester=(kdsService*)kdsLookup(NULL,"services.showers",NULL).ptr))
    errlog(KLOG_ERROR,KERR_NOENT,"cannot retrieve pager service");
  return intleave(SUCCESS);
}

void reset()
{
  enter(DBINIT,"io::~test");
  nfoUnregister("iotest",pannel);
  leave();
}

// those names will be used to send messages to our backend "server"
char *testsNames[]={
  "timeout","timeburst"
};

char *testsInfos[]={
  /* timeout */
  "Connects to the \"sys.time\" service and issue a request\0"
  "to receive an event after 10 seconds. The value of uptime:\0"
  "will be compared so that we can ensure the proper amount of\0"
  "time has elapsed. The sender process will enter the WAIT state\0"
  "until the event is received. A log entry will confirm the timeout\0\n",
  /* timeburst */
  "Connects to \"sys.time\" service and request for N timeout in a row\0"
  "This should stress the Events processing engine and see if it can deal\0"
  "with class-based prioritized events, etc.\0\n"
};



/************
** SERVER METHODS
** these are all the "true" tests.
*************/

extern int DbMsk;

kSemaphore *s=NULL;

void timeUnlock(eId id, dword d1, dword d2)
{
  enter(DBINIT,"time::unlock");
  log(KLOG_LOG,0,"timing test event %x received.",id);
  log(KLOG_LOG,0,"sem@%x: count=%i, waiter=%x",s,s->count,s->waiters);
  DbMsk|=DBSYNC;
  ksemSignal(s);
  DbMsk&=~DBSYNC;
  log(KLOG_LOG,0,"sem@%x: count=%i, waiter=%x",s,s->count,s->waiters);
  leave();
}


kError timeTest(void*x, void*m)
{
  /* we can safely declare the handler locally: it will be 
   * copied to the definition during eRegister
   */
  struct eHandler handler={ 
    type:EVT_KERNEL,
    code:timeUnlock 
  };

  eId id=eCUSTOM(getSysGlocals()->thread->id,
		 ++getSysGlocals()->thread->events.UID);
  if (!(s=ksemNew(0))) errlog(KLOG_ERROR,0,"cannot create semaphore!");
  if (eRegister(id,id,EPRIO_NORMAL,&handler,NULL)
      && ti_setAfter(100,id)) {
    log(KLOG_LOG,0,"timing test event %x sent, waiting on %x",id,s);
    ksemWait(s);
    log(KLOG_LOG,0,"timing test completed. return to the test loop.");
    ksemKill(s);
    s=NULL;
    return KERR_OK;
  }
  
  return errno?errno:KERR_UNKNOWN;
}

kSemaphore *s2=NULL;

void timeBurstUnlock(eId id, dword d1, dword d2)
{
  log(KLOG_LOG,0,"timing burst test event %x(%i,%i) received.",id,d1,d2);
  ksemSignal(s2);
}

kError timeBurstTest(void *s, void *m)
{

  struct eHandler handler={ 
    type:EVT_KERNEL,
    code:timeBurstUnlock 
  };

  eId id=eCUSTOM(getSysGlocals()->thread->id,
		 ++getSysGlocals()->thread->events.UID);
  s2=ksemNew(0);

  if (eRegister(id,id,EPRIO_NORMAL,&handler,NULL)) {
    int i;
    for (i=0;i<3;i++)
      if (!ti_setAfter(100,id)) break;
    log(KLOG_LOG,0,"%i-burst timing test event %x sent",i,id);
    while (i) {
      log(KLOG_LOG,0,"still waiting for %i events",i);
      ksemWait(s2);
      i--;
    }
    log(KLOG_LOG,0,"burst test completed successfully");
  }
  ksemKill(s2);
  s2=NULL;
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

  printbox(con,0,2,80,22,bigBox);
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

  enter(DBMISC|DBNFO|DBINT,"testio::launch");
  strcpy(buffer,"io-check:");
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
     interface("io-check",{"timeout","timeburst"});
end
