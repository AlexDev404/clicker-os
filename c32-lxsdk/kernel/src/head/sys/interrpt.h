/******************************************************************
 ** Definitions for the interrupts/exceptions handling.          **
 ** WARNING: exceptions State is IA-32 specific!                 **
 **--------------------------------------------------------------**
 ** Initial Release 25/8/00 (Pype)                               **
 ** Last Debug      -nope-                                       **
 ** Last Change     -nope-                                       **
 ******************************************************************/

#ifndef __INTERRPT_H
#define __INTERRPT_H
#include <sys/io.h>

typedef enum irqFlags {
  IRQ_ACTIVE=1,
  IRQ_BLOCKMASK=6,
  IRQ_BLOCK=2, 
  IRQ_MAYBLOCK=6, 
  IRQ_LEVELBLOCK=4, 
  IRQ_USER=8,
  IRQ_EXCEPTION=16
} irqFlags;

//! additionnal informations about an IRQ-handler
typedef struct irqInfo
{
  irqFlags flags:8;       //!< Behaviour with other handlers
  int priority:8;         //!< priority level: 15=kernel .. 0=user
  unsigned int tss:16;    //!< receiver task if IRQ_USER is set
} irqInfo;

typedef enum irqPriority {
  IRQ_PUSER=0,
  IRQ_PLOW=4,
  IRQ_PNORMAL=8,
  IRQ_PHIGH=12,
  IRQ_PMAX=15,
} irqPriority;

//! the priority level at which IRQ will be listened again (if sti)
#define IRQ_UNLOCK_PRIORITY 8

//! interrupt/exception handler
/*! processIrqList and processExcList sweep irqHandler lists
  and call functions that have been registered for the "event"
*/
typedef struct irqHandler
{
  int (*code)(int no,void *data); //!< function to call
  void *data;                     //!< function environment
  irqInfo info;                   //!< management infors
  struct irqHandler* next;        
} irqHandler;

//! handlers table for exceptions
extern irqHandler *excHandlers[32];

//! handlers table for hardware interrupts
extern irqHandler *irqHandlers[16];


/*! macros for manipulating int numbers and int lists . */
#define exc(x) (x)
#define irq(x) 0x20+(x)

#define irqListHead(y)\
   (y >= 0 && y < 0x20)?excHandlers[y]:\
   ((y < 0x30)?irqHandlers[y-0x20]:NULL)

#ifndef __MODULE__
/*! initialize a irqHandler structure and insert it at it's
   right place in the list.
*/
void irqSetHandler(int intno, irqHandler *toset,
		   int(*code)(int,void*), void *data,
		   irqFlags flags, int priority);

/*! remove a handler from a list */
void irqRemoveHandler(int intno, irqHandler *toset);
/*! attach a task to an interrupt handler */
void irqInstallTask(int no, word tss);
void irqInstallHandler(int no, void (*hndlr)(), int dpl);
#endif
/*! process a handlerslist and call each that needs it. */
void processIrqList(int no);

typedef struct excCpuState{
  dword es,ds,fs,gs,ss;
  dword edi,esi,ebp,esp,ebx,edx,ecx,eax;
  dword number,errcode;
  dword eip,cs,flags;
} excCpuState;

void processExcList(excCpuState *state);


//! returns SUCCESS if irq are enabled
#ifdef __IA32__
static __inline__
int irqEnabled()
{
	int f;
	asm volatile ("pushf;popl %0":"=g" (f));
	return f & (1<<9);
}

/*! sends the PIC chip (8259a) that we're ready for more interrupts.
 *  as pics are cascaded for int 8-15, if no>=8, we will have to send
 *  a 'clearance code' for *both* master and slave PICs
 */
static __inline__
void irqUnlock(int no)
{
  if (no>=8) outb(0x20,0xa0);
  outb(0x20,0x20);
}
#endif /* IA32 */

#endif /* INTERRPT_H */


