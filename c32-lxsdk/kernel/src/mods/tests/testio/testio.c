/* -- slang -- */
/***
 * I/O subsystem test module.
 * This is quite a high-level one, using services internally to
 * interface backend and front end. A nice programming tutorial, indeed.
 * We assume the "services.shower" service will have one interface for
 * each registered info shower, having the same name for both shower pannel
 * and backend server avoiding the risk of names collisions
 *-------------------------------------------------------------------------
 * Initial Release : pype - somewhere around aug. '01
 * Last changes:
 * 25.6.3 : giving "readMBR" a try ...
 * Last Debug : 
 *   pype@15.07.03 - unlocking buffer after the MBR test is completed
 *   pype@15.07.03 - fixing stupid display bug.
 */

#include <api/kernel.api>

#define __TIMING_WAKEUP_PREFIX(x) ti##x
#define __DEV__DISK_BLOCK_PREFIX(x) hdd##x
#define __SYS__SHOWINFO_BASIC_PREFIX(x) nfo##x
#define __DISPLAY_BOX_PREFIX(x) print##x
#include <sys/global.h>

#include <api/display.api>
#include <api/iobasics.api>
#include <api/ioman.sym>
#include <api/disk.api>
#include <sys/display.h>
#include <sys/showinfo.h>
#include <sys/thread.h>
#include <sys/eclass.h>
#include <slang.h>

char *customerror;


char* ioerrmsg[]={
  "device not found",
  "driver not found",
  "remaining device",
  "cannot map buff.",
  "cannot lock buff",
  "no device class!",
  
};


/***************
** GENERAL MODULE DEFINITIONS
****************/

#define TEST_CASES 3

server("iotest","showers")
_thread_("self-owned") myThread;
_queue_("default") myQueue;

// this is our test-server. Functions will be called to start tests.
implements("io-check")
method("timeout") timeTest(void*,void*);
method("timeburst") timeBurstTest(void*,void*);
method("readmbr") diskReadMbr(void*, void*);
end
end

int pannel;

nfoDisplayCallback display;
kdsService *tester;

client("timing","wakeup") tiClient;
client("display","box") printClient;
client("sys.showinfo","basic") nfoClient;
//client("dev.disk","block") hddClient;

symbols
import("services.dev.disk") kdsService *hdd;
end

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
  "timeout","timeburst","readmbr",NULL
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
  "with class-based prioritized events, etc.\0\n",
  /* read disk */
  "Attempt to read the MBR of ATA disks (ids located under disk.ide0.* and\0"
  "disk.ide1.*) and display what could be a partition list for those disks.\0\n"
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
      && tiSetAfter(100,id)) {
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
      if (!tiSetAfter(100,id)) break;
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
  return KERR_OK;
}

kError diskReadMbr(void* s, void*m)
{
  int dev[4]={},i;
  console *con=(console*) m;
  byte *sector=kalloc(KMEM_USER,2048);
  ioPagesList *pl=NULL;
  kdsNamer *disks=NULL;
  static char *names[]={
    "ide0.master.ID","ide0.slave.ID","ide1.master.ID","ide1.slave.ID"
  };
  eId event=eCUSTOM(getSysGlocals()->thread->id,
		    ++getSysGlocals()->thread->events.UID);


  enter(DBIO,"read disks MBR");

  if (!(pl=ioBufferLock(sector, 512*4))) return intleave(FAIL);

  sign("locked buffer: %i pages starting with %x +%x",
       pl->npages, pl->frames[0], pl->offset);
  anykey();

  printBox(con,22,13,36,6,smallBox);
  kprintc(con,"%C:: scanning partitions ::",CON_GOTO(28,13));

  disks=kdsLookup(NULL,"system.device.disk",NULL).set;
  if (!disks) {
    customerror="kds://system.device.disk.* not found";
    return intleave(-1);
  }

  for (i=0;i<4;i++) {
    ioError err;
    byte *sect;
    struct hdd_read_msg m={0,0,1,pl,512*i,event};
    //    kMutex interrupts;

    memset(sector+512*i, 0,512);

    sect=sector+512*i;

    sign("now trying to resolve %s:",names[i]);
    anykey();
    dev[i]=kdsLookup(disks,names[i],NULL).i;
    sign("%i\n",dev[i]);
    
    kprintc(con,"%C%s %1x",CON_GOTO(24,14+i),names[i],dev[i]);
    /* XXX : replace this by a eBlock(EVT_CUSTOM) call
     */

    eBlock(event,event);

    m.dev=dev[i];
    if ((err=kdsSend(hdd,"block:read",&m))==KDSE_OK) {
      err=m.status;
      anykey();
      if (eWait(event,event,NULL)==event) err=KERR_IO_OK;

      
      log(KLOG_LOG,0,"read completed with status %x (target=%x)",err,sect);
      kprintc(con,"%C%2x %2x %2x %2x %c",CON_GOTO(42,14+i),
	      sect[0x1C2], sect[0x1D2], sect[0x1E2], sect[0x1F2],
	      (sect[0x1FE]==0x55 && sect[0x1FF]==0xAA)?'A':'-');
    }
    anykey();

    switch(err) {
    case KERR_IO_OK:
      kprintc(con,"%C%2x %2x %2x %2x %c",CON_GOTO(42,14+i),
	      sect[0x1C2], sect[0x1D2], sect[0x1E2], sect[0x1F2],
	      (sect[0x1FE]==0x55 && sect[0x1FF]==0xAA)?'A':'-');
      break;
    case KERR_PARAM:
      kprintc(con,"%C-- no mbr  --",CON_GOTO(42,14+i));
      break;
    case KERR_HARDWARE:
      kprintc(con,"%Cb4|) $ekt0R  ",CON_GOTO(42,14+i));
      break;
    case KERR_IOERROR ... KERR_IOLASTERROR:
      kprintc(con,"%C%s",CON_GOTO(42,14+i),ioerrmsg[err-KERR_IOERROR]);
      break;
    default:
      kprintc(con,"%C--no driver--",CON_GOTO(42,14+i));
      break;
    }
  }
  ioBufferUnlock(pl,sector, 512*4);
  return intleave(KDSE_OK);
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
  kprintc(con,"%C",CON_COLOR(LGREY,BLACK));
  for (text=testsInfos[selected],i=0;text && *text!='\n';
       text+=strlen(text)+1,i++)
    kprintc(con,"%C%s",CON_GOTO(2,12+i),text);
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

  enter(DBMISC|DBNFO|DBINT,"testio::launch");
  strcpy(buffer,"io-check:");
  strcpy(buffer+9,testsNames[selected]);
  kprintc(con,"%C testing ...                                   ",CON_GOTO(2,22));

  err=kdsSend(tester,buffer,con);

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
  default:
	kprintc(con,"%C failed:%s",CON_GOTO(2,22),customerror);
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
     interface("io-check",{"timeout","timeburst","readmbr"});
end
service("dev.disk","device")
     interface("block",{"read","write","sync"});
end
