/**************************************************************
 ** System clock setup                                       **
 **----------------------------------------------------------**
 ** install the system handler that will receive clock ticks **
 ** the current code try to set up the clock speed at 1KHz.  **
 ** if this can't be achieved (for instance, because we're   **
 ** running on a too slow virtual processor), the default    **
 ** clock speed is kept                                      **
 **----------------------------------------------------------**
 ** initial release : pype, a long time ago                  **
 ** last change: pype@23.7.3 : clock speed defined at runtime**
 **************************************************************/
@plugin "symbols.pl"
#include <sys/global.h>
//#include <einstein.h>
#include <sys/display.h>
#include <sys/interrpt.h>
#include <sys/error.h>
#include <sys/io.h>
#include <sys/mutex.h>

/*#ifndef __VIRTUAL_PROCESSOR__
  #define __FAST_CLOCK__
  #else
  #undef __FAST_CLOCK__
  #endif
*/
//#define __PARANOIA__

irqHandler clockHandler={pname:"clock.c"};

//! system uptime. Guaranteed increases at 18.2Hz whatever TICKS does. (??)
extern int uptime;
//! counts ticks down between two uptimes.
       int ticks;
extern int pgNbFaults;
int highFaults;
int totalFaults;
int faulttime;

//! tells how fast the clock goes (i.e. how many ticks between two 'uptime's)
int fastClock;

static int _handler(int no, void *data)
{
  if (fastClock) {
    ticks--;
    if (!ticks) {
      uptime++;
      ticks=99;
    }
  } else uptime++;

  totalFaults+=pgNbFaults;
  if (pgNbFaults>16) {
    if (!highFaults) {
	log(KLOG_WARNING,0,"high page faults rate : %i",pgNbFaults);

    }
    highFaults++;
  } else if (highFaults>1) {
	log(KLOG_WARNING,0,"page faults burst : %i tics, %i faults (%i parsec)",
		highFaults,totalFaults,totalFaults/highFaults);
	totalFaults=0;
	highFaults=0;
  }

  pgNbFaults=0;
  return SUCCESS;

}

/** tells the CPU speed 
 * This is just meant to detect automatically whether we can go at 1KHz or not
 * this is a bit heuristic, though ...
 * BOCHS: 0x8562
 * 1GHZ : 0xFFF6
 **/
kStatus clockDetect()
{
  unsigned i, lo, hi;
  kMutex interrupts;
  kSysLock(interrupts);
  // binary counter, mode 2, rw (lo first) on counter 0.
  // the counter will decrease its value at the speed of 
  outb(0x34, 0x43);
  outb(0,0x40);
  outb(0,0x40);

  for (i=0x2000;i>0;i--);

  outb(0x04,0x43);
  lo=inb(0x40);
  hi=inb(0x40);
  kSysUnlock(interrupts);
  
  kprint("relative clock speed : %x\n",hi*256+lo);
  /*  {
      dword stepping, features;
      asm volatile("cpuid":"=a"(stepping),"=d"(features):"0"(0x1));
      kprint("cpu stepping %x, features %x",stepping, features);
    }*/
  return (hi*256+lo)==0 || (hi*256+lo)>0x9000;
}

group "ksyms" {
/*! waits for a given amount of nanonsecond
 */
  void public nanosleep(unsigned count) {
    unsigned usec=((count/1000)*1193)/1000;
    byte lo,hi,lo2,hi2;
    
    do {
      lo2=lo=inb(0x40);
      hi2=hi=inb(0x40);
      for (;lo==lo2 && hi==hi2;) {
	lo2=inb(0x40);
	hi2=inb(0x40);
      }
    } while (usec--);
  }
}

/**** modinit_h ****/
kStatus clockInit()
{
  enter(DBINIT,"clock setup");
  fastClock=clockDetect();
  sign("installing interrupt handler");
  irqSetHandler(irq(0),&clockHandler,
		_handler,NULL,
		IRQ_ACTIVE|IRQ_LEVELBLOCK,1);

  if (fastClock) {
    kprint("clock set at 1KHz");
    ticks=100;
    fastClock=100;
    outb(0x36,0x43);
    outb(1193%256,0x40);
    outb(1193/256,0x40);
  } else 
    kprint("slowed down for Virtual CPU support");

  return intleave(SUCCESS);
}


/**** modinit ****
 {"Clock",INIT_STAGE1|INIT_CORE,clockInit},
*****************/

