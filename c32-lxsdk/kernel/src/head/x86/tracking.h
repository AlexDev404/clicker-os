/**********************************************************
 ** Implementing glocal tracking array for X86.          **
 **------------------------------------------------------**
 ** We expect the %gs segment to point at the kTracker   **
 ** structure. The __kr_ready() macro allows us to check **
 ** if this is the case, assuming that interrupt calls   **
 ** have cleared any userworld-defined GS value ...      **
 **------------------------------------------------------**
 ** Initial release: pype@24.08.04                       **
 *********************************************************/

#ifndef __X86_TRACKING_H
#define __X86_TRACKING_H


//! reads the actual recovery point and returns it.
static inline kRecovery* __kr_get_point(void) 
{
  kRecovery* kr;
  asm  ("movl %%gs:%1,%0":
		"=r"(kr):
		"m"(((kTracker*)0)->recovery));
  return kr;
}

//! define a new recovery point.
static inline void __kr_set_point(kRecovery* kr) 
{
  asm volatile  ("movl %0,%%gs:%1"::
		"r"(kr),"m"(((kTracker*)0)->recovery));
}

static inline kStatus __kr_ready(void)
{
  kStatus ok;
  asm volatile("mov %%gs,%0":"=g"(ok));
  return ok;
}

static inline void __kr_load_segment(word segment)
{
  asm volatile("mov %0,%%gs"::"g"(segment));
}


static inline unsigned __kr_get_index(void)
{
  unsigned idx;
  asm ("movl %%gs:%1,%0":"=r"(idx):
	       "m"(((kTracker*)0)->free));
  return idx;
}

static inline void __kr_increment_index(void)
{
  asm volatile ("addl %0,%%gs:%1"::
	       "g"(sizeof(kResumer)),"m"(((kTracker*)0)->free));
}

static inline void __kr_set_index(unsigned idx)
{
  asm volatile ("movl %0,%%gs:%1"::
	       "r"(idx),"m"(((kTracker*)0)->free));
}

static inline void __kr_get_resume(unsigned idx, kResumer* ks)
{
  asm volatile ("movl %%gs:%2,%0; movl %%gs:%3,%1":
	       "=r"(ks->item),"=r"(ks->resume):
	       "m"(((kTracker*)0)->res[idx].item),
	       "m"(((kTracker*)0)->res[idx].resume)
	       );
}

static inline void __kr_set_resume(unsigned idx, void* item, kResumeFct *rf)
{
  asm volatile ("movl %0,%%gs:%2; movl %1,%%gs:%3"::
	       "r"(item),"r"(rf),
	       "m"(((kTracker*)0)->res[idx].item),
	       "m"(((kTracker*)0)->res[idx].resume)
	       );
}


static inline void* __kr_get_stack(void)
{
   dword ebp=0;
   asm  ("mov %%ebp,%0":"=g"(ebp));
   return (void*) ebp;
}

struct kTrackerInternals {
  unsigned size;
  word segment;
  kTracker _;
};

#endif
