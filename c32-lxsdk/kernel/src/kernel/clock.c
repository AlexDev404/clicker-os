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
  outb(0x43,0x34);
  outb(0x40,0);
  outb(0x40,0);

  for (i=0x2000;i>0;i--);

  outb(0x43,0x04);
  lo=inb(0x40);
  hi=inb(0x40);
  kSysUnlock(interrupts);
  
  kprint("relative clock speed : %x\n",hi*256+lo);
  return (hi*256+lo)==0 || (hi*256+lo)>0x9000;
}

group "ksyms" {
/*! waits for a given amount of nanonsecond
 *  we're currently polling the PIT chip, making the best precision
 *  at 0.838 microseconds.
 */
  void public nanosleep(unsigned count) {
    unsigned usec=1+((count/1000)*1193)/1000;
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
/**
 * following code is due to durand@mega-tokyo.com.
 */

// From Ralf Brown's list

#define COUNTER_2              (1<<7)
#define RW0_15                  (3<<4)
#define MODE_ZERO_DETECTION    0
#define BINARY_COUNTER          0

// Keyboard Controller Flags

#define KBD_SPEAKER_DATA_STATUS    (1<<1)
#define KBD_CLOCK_GATE_TO_SPEAKER  (1<<0)
#define KBD_TIMER2_CONDITION        (1<<5)

#define HZ          100
#define PIT_HZ      1193180        // PIT clock HZ

#define START_COUNT    ( 5 * PIT_HZ / HZ )
#define COUNT_TIME      ( 5 * 1000000 / HZ )


static inline dword udiv( unsigned long long dividend, dword divisor, dword *rem )
{
    dword quotient;
    dword remainder;

    asm volatile
            (  "mov %2, %%edx\n"
              "mov %3, %%eax\n"
              "mov %4, %%ecx\n"
              "divl %%ecx\n"
              "mov %%eax, %0\n"
              "mov %%edx, %1\n"

              : "=g" (quotient), "=g" (remainder)
              : "g" ( ((dword)((dividend) >> 32) & 0xFFFFFFFF) ),
                "g" (  (dword) (dividend        & 0xFFFFFFFF)  ),
                "g" ( divisor )

              : "eax", "edx", "ebx"
              );

    *rem = remainder;
    return quotient;
}

static inline unsigned long long rdtsc()
{
  unsigned long long  x;
  asm volatile (".byte 0x0f,0x31" : "=A" (x));
  return x;
}

static unsigned long calibrate_tsc()
{
    unsigned long long diff, datime;
    dword rem;
    unsigned long count = 0;

    // Turn the speaker off and clear status
    outb( 0x61, (inb(0x61) & ~(KBD_SPEAKER_DATA_STATUS) ) | KBD_CLOCK_GATE_TO_SPEAKER );
    outb( 0x43, (COUNTER_2 | RW0_15 | MODE_ZERO_DETECTION | BINARY_COUNTER) );
    outb( 0x42, (START_COUNT & 0xff) );
    outb( 0x42, (START_COUNT >> 8) & 0xff );

    // Wait until timer 2 fires
    diff = rdtsc();
    while ( ( inb( 0x61 ) & KBD_TIMER2_CONDITION ) == 0 ) count++;
    diff = rdtsc() - diff;

    if ( (diff > (1ULL<<32)) || ( diff <= COUNT_TIME) ) return 0;
                            // Ensure division won't cause exception.

        // Scale to preserve accuracy, otherwise we only get KHz equivalents
    datime = COUNT_TIME;
    datime = datime << 32;

    return udiv( datime, (dword)(diff & 0xFFFFFFFF), &rem );
}

/** end of durand's contribution */


/**** modinit_h ****/
kStatus clockInit()
{
  kMutex interrupts;
  dword rem;
  enter(DBINIT,"clock setup");
  kSysLock(interrupts);
  {
    unsigned long tsc=calibrate_tsc();
    if (tsc) 
      kprintc(banners,"CPU at %iMHz --",udiv((1ULL<<32),tsc,&rem));
    else 
      kprintc(banners,"in a bochs");
  }
  kSysUnlock(interrupts);

  fastClock=clockDetect();
  sign("installing interrupt handler");
  irqSetHandler(irq(0),&clockHandler,
		_handler,NULL,
		IRQ_ACTIVE|IRQ_LEVELBLOCK,1);
  


  if (fastClock) {
    kprint("clock set at 1KHz");
    ticks=100;
    fastClock=100;
    outb(0x43,0x34);
    outb(0x40,1193%256);
    outb(0x40,1193/256);
  } else 
    kprint("slowed down for Virtual CPU support");

  return intleave(SUCCESS);
}


/**** modinit ****
 {"Clock",INIT_STAGE1|INIT_CORE,clockInit},
*****************/

