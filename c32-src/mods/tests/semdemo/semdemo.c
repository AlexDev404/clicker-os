/* -- slang -- */
/******************************************************************************
 ** Threads testings.                                                        **
 **--------------------------------------------------------------------------**
 ** Builds 2 new threads that will display an activity bar on main console.  **
 ** 
 ** To make debug easier, we also include a additionnal HANDLER for PageFaults*
 ** which will trace the stack call from %eip and %ebp values.               **
 **--------------------------------------------------------------------------**
 *****************************************************************************/

#define __MODULE__
#include <sys/global.h>
#include <sys/display.h>
#include <koLib/share.h>
//#include <koLib/setavl.h>
//#include <koLib/cursor.h>
#include <sys/interrpt.h>
#include <sys/sched.h>
#include <glocals.h>
#include <usemod.h>
#include <slang.h>

//extern dword last_eip;

char activity[]="|/-\\|/-\\";
char activity2[]="]|[|";

symbols group("system")
     import("uptime") int* uptime;
end
end
//extern console logCon;
kSemaphore *sem;



void test1() {
  int time;
  word gs,fs,es,ds;
  log(KLOG_LOG,0,"running task %x",kCurrentTask());
  log(KLOG_LOG,0,"task %x has display buffer %x",
	kCurrentTask(),getSysGlocals()->dsp_buffer);
  kprint("%C",CON_CLEAR);
  log(KLOG_LOG,0,"task %x has display buffer %x",
	kCurrentTask(),getSysGlocals()->dsp_buffer);

  asm ("mov $0x18,%%ax;movw %%ax,%%gs":::"eax");

  asm ("movw %%ds,%0":"=g"(ds));
  asm ("movw %%es,%0":"=g"(es));
  asm ("movw %%fs,%0":"=g"(fs));
  asm ("movw %%gs,%0":"=g"(gs));


  while(1) {
    time++;
    ksemWait(sem);
    kprint("%Ccurrent task is %x",CON_GOTO(1,1),kCurrentTask());
    kprint("%Cdisplay buffer %x, offset %x",CON_GOTO(1,3),
		getSysGlocals()->dsp_buffer,
		getSysGlocals()->dsp_ptr);
    ksemWait(sem);
    kprint("%C%c",CON_GOTO(10,10),activity[time%4]);
    kprint("%Cds=%4x es=%4x fs=%4x gs=%4x",CON_GOTO(2,12),ds,es,fs,gs);
    //    last_eip=0;
  }
}

void recursive() {
    int i,j;
start:
    kprint("%Ccurrent task is %x",CON_GOTO(1,1),kCurrentTask());
    kprint("%Cdisplay buffer %x, offset %x",CON_GOTO(1,3),
		getSysGlocals()->dsp_buffer,
		getSysGlocals()->dsp_ptr);
    ksemSignal(sem);
    //    last_eip=0;
    for (i=*uptime;i==*uptime;)
	kprint("%C%c",CON_GOTO(20,10),activity2[j%4]);
    j++;
    for (i=*uptime;i==*uptime;)
	kprint("%C%c",CON_GOTO(20,10),activity2[j%4]);
#ifdef __TEST_STACK_OVERFLOW__
    recursive();
#else
    goto start;
#endif
}

void test2() {
  int time;
  log(KLOG_LOG,0,"running task %x",kCurrentTask());
  log(KLOG_LOG,0,"task %x has display buffer %x",
	kCurrentTask(),getSysGlocals()->dsp_buffer);
  kprint("%C task %x: time @ %x",CON_GOTO(2,13),kCurrentTask(),&time);
  time=0x12345678;
  kprint("%C and time = %x",CON_GOTO(2,14),time);
  recursive();
}

irqHandler dispatchDebug_handler;
kThread *t1;
kThread *t2;

//! Handler pour la commutation preemtpive.
kStatus dispatchDebugHandler(int no,void* d)
{
  int i;
  excCpuState *stat=(excCpuState*)no;
  kDispatcher *disp=(kDispatcher*) d;
  dword *ebp;

  logBackTrace((dword*)stat->ebp);
  //  kprintc(&logCon,"last interrupted eip:%x\n",last_eip);
  return FAIL;
}




/**** modinit_h ****/
kStatus init()
{
  int i;
  kDispatcher *sysDispatcher=
    kdsLookup(NULL,"services-var.sys.scheduler.dispatchers.CPU0",NULL).ptr;

  t1=threadCreate(NULL,test1,0,NULL);
  t2=threadCreate(NULL,test2,0,NULL);

  enter(DBINIT,"semaphoreDemo::Init");
  //  sstkclass=moFindClass(((kid32){name:"SSTK"}).id);

  if (!t1 || !t2) goto fail;

  sign("got threads %x and %x",t1->tss,t2->tss);
  if (sysDispatcher) {
    irqSetHandler(exc(0x0e),&dispatchDebug_handler,
		  dispatchDebugHandler,sysDispatcher,
		  IRQ_ACTIVE|IRQ_EXCEPTION,6);
  }
  sign("allocating a new semaphore...");
  sem=ksemNew(1000);
  if (!sem) goto fail;

  threadActivate(t1);
  threadActivate(t2);

  sign("got %x\n",sem);
  return intleave(SUCCESS);
  
 fail:
  log(KLOG_ERROR,0,"Cannot initialise semaphore demo module.\n "
      "Releasing resources (threads %x & %x, semaphore %x)",t1,t2,sem);
  if (t1) threadKill(t1->tss);
  if (t2) threadKill(t2->tss);
  if (sem) ksemKill(sem);
  return intleave(FAIL);
  
}

reset() 
{
  log(KLOG_LOG,0,"stopping demonstration");
  if (!threadKill(t1->tss) ||
      !threadKill(t2->tss)) 
    log(KLOG_WARNING,0,"error occured while releasing resources!");
  ksemKill(sem);
}
