//#define __NO_DEBUG__
#include <sys/global.h>
#include <sys/interrpt.h>
#include <sys/io.h>
#include <sys/display.h>
#include <sys/tracking.h>
#include <sys/sos.h>

extern int skiplevel;

static __inline__ int getDebugDetects()
{
   int ret;
   asm("mov %%dr6,%0":"=r"(ret));
   return ret;
}

static __inline__ int getDebugConfig()
{
    int ret;
    asm("mov %%dr7,%0":"=r"(ret));
    return ret;
}

kStatus debugHandler(int code, void* data)
{
    int detects=getDebugDetects();
    int config=getDebugConfig();
    int breakpoint;
    vaddr_t addr;
    byte c;
    excCpuState* stat=(excCpuState*)code;

    enter(DBINT,"debugHandler");
    sign("config is %i",config);
    SOS_show(1);
    kprintc(&(banners[1]),"%C<bug>",CON_GOTO(0,0));
    for (breakpoint=0;detects && breakpoint<4;
	 detects=detects>>1,breakpoint++)
	   if (detects%2) break;

    if (breakpoint==4) {
      /* for some odd reason, INT 01 was called and no debug register is set... */
      log(KLOG_PANIC,0,"DEBUG exception with detects=%x, config=%x",
	  getDebugDetects(),getDebugConfig());
      kaDumpLog(kGetAction());
      return intleave(FAIL);
    }


    kprintc(&(banners[1])," breakpoint %i -- ",breakpoint);
    /*    while(inb(0x60)<128);
	  while((c=inb(0x60))>128);
	  skiplevel=-1;
    */
    switch(breakpoint) {
    case 0: asm("mov %%dr0,%0":"=r"(addr)); break;
    case 1: asm("mov %%dr1,%0":"=r"(addr)); break;
    case 2: asm("mov %%dr2,%0":"=r"(addr)); break;
    case 3: asm("mov %%dr3,%0":"=r"(addr)); break;
    default: addr=INV_VADDR;
    }

    kprintc(&(banners[1]),"@ %x",addr);
    //    kprintc(&(banners[1]),"= %x",*((int*)a2l(addr)));

    while(inb(0x60)<128);
    while((c=inb(0x60))>128);
    skiplevel=-1;

    if (c==1) {
      SOS_show(2);
      log(KLOG_LOG,0,"HARDWARE DEBUG %i@%x",breakpoint,addr);
      logBackTrace(stat->ebp);
      while(inb(0x60)<128);
      while((c=inb(0x60))>128);
    }
    if (c==55) SOS_exit();
    return intleave(SUCCESS);
}

irqHandler debugIrqHandler={pname:"kernel DEBUG exception"};

extern irqHandler* excHandlers[];


/**** modinit_h ****/
kStatus hdInit()
{
   enter(DBINIT,"i386 Debugger");
   sign("setting breakpoints for write at %x and %x",excHandlers+0x0e,NULL);

   irqSetHandler(exc(1),&debugIrqHandler,
		 debugHandler,NULL,
		 IRQ_ACTIVE|IRQ_MAYBLOCK|IRQ_LEVELBLOCK|IRQ_EXCEPTION,7);
   sign("installing a DEBUG TRAP handler\n");
   anykey();

   //   setBreakPoints(excHandlers+0x0e,NULL);


   return intleave(SUCCESS);
}
/**** modinit ****
      {"i386 Debug",INIT_STAGE1|INIT_CORE,hdInit},
******************/
