//#define __NO_DEBUG__

#include <sys/global.h>
#include <einstein.h>
#include <sys/display.h>
#include <sys/interrpt.h>
#include <sys/error.h>
#include <sys/io.h>

#ifndef __VIRTUAL_PROCESSOR__
#define __FAST_CLOCK__
#else
#undef __FAST_CLOCK__
#endif
#define __PARANOIA__

irqHandler clockHandler={pname:"clock.c"};

extern int uptime;
       int ticks;
extern int pgNbFaults;
int highFaults;
int totalFaults;
int faulttime;

static int _handler(int no, void *data)
{
#ifdef __FAST_CLOCK__
  ticks--;
  if (!ticks) {
#endif
	uptime++;
#ifdef __FAST_CLOCK__
	ticks=99;
  }
#endif
  totalFaults+=pgNbFaults;
  if (pgNbFaults>16) {
    if (!highFaults) {
	log(KLOG_WARNING,0,"high page faults rate : %i",pgNbFaults);
//	faulttime=uptime;
    }
    highFaults++;
  } else if (highFaults>1) {
	log(KLOG_WARNING,0,"page faults burst : %i tics, %i faults (%i parsec)",
		highFaults,totalFaults,totalFaults/highFaults);
	totalFaults=0;
	highFaults=0;
  }

  pgNbFaults=0;
#ifdef __PARANOIA__
#ifdef __VISUAL_CLOCK__
  /** flash the upper-left corner of the screen */
  (*(char*)a2l((char*)0xB8003))++;
#endif
#endif
  return SUCCESS;

}
/**** modinit_h ****/
kStatus clockInit()
{
  enter(DBINIT,"clock setup");
  sign("installing interrupt handler");
  irqSetHandler(irq(0),&clockHandler,
		_handler,NULL,
		IRQ_ACTIVE|IRQ_LEVELBLOCK,1);
#ifdef __FAST_CLOCK__
  sign("speeding up to 1KHz");
  ticks=100;
  outb(0x36,0x43);
  outb(1193%256,0x40);
  outb(1193/256,0x40);
#else
  kprint("slowed down for Virtual CPU support");
#endif
  return intleave(SUCCESS);
}


/**** modinit ****
 {"Clock",INIT_STAGE1|INIT_CORE,clockInit},
*****************/

