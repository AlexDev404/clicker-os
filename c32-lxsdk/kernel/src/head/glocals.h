#ifndef __GLOCALS_H
#define __GLOCALS_H

#ifndef __NO_GLOCALS__
//! cache for selectors resolving.
/*! Everytime a successful access is made to a user data segment, it
 *  will be registered in that cache. We're sure that a selector in
 *  that cache is for a user-accessible data segment
 */
struct userResolver {
  word selector; // a segment selector for user data segment
  dword USSoffset;// resolved offset against USS segment
};

#ifndef __NO_PENDING_OPS_CONTROL__
#include <koLib/bitfield.h>
#endif

/*! this structure describe every information "glocal"
 *  to a thread in system-mode.
 *  \see ../cake/threads.html cake about threads.
 */
typedef struct sysGlocals {
  struct kThread *thread;       //!< thread-structure pointer.
  struct kDispatcher *dispatch; //!< current thread dispatcher.
  struct pgSpace *space;        //!< related address space.
  char *dsp_buffer;             //!< kprint buffer.
  int dsp_ptr;                  //!< offset in kprint buffer
  int _DbTop;
  struct userResolver *userSegments; //!< a cache for selector->offset.
  struct kStringBuffer *kdsToString; //!< kds "toString()" string buffer.
#ifndef __NO_PENDING_OPS_CONTROL__
  //! a semaphore to be signalled when a pending async kernel operation is done
  struct kSemaphore *pending_ops; 
  int pending_ops_count;
  //! and now the mask that tells which operations should be signalled.
  dword pending_ops_mask[bitarray(256,1)];
#endif
  struct glocalEvents *events;
} sysGlocals;



/*! make sure the new sysglocals is initialized regardless of *where*
 *  it was initialized.
 *  If you wish to assume a variable in SysGlocals is always initialized
 *  correctly, please initialize it HERE...
 *  You can safely assume other variables are initialized to 0 ...
 */
static inline void sysGlocalsInit(sysGlocals* sg, struct kThread * t, 
				  struct pgSpace *spce) 
{
  memset(sg,0,sizeof(sysGlocals));
  *sg=(sysGlocals) {
    thread:t,
    space:spce,
    _DbTop:1,
  };
}


/*! this structure describe the glocal variable for user-mode.
 *  as the kernel use the fields of this structure, the glocals
 *  structure of a programming environment MUST be an extension
 *  of this structure.
 */
typedef struct kGlocals {
  int __errno; //!< used to store the last occured error.
  /*!< \see kError */
} kGlocals;

//! Glocals pointers
/*! This structure is located at limit(ss)-sizeof(kGlocalsPointers)+1
 *  in each "regular" stack allocated by the system.
 */
struct kGlocalsPointers {
  struct sysGlocals *__sys; //!< limit(ss)-11 : system variables
  struct kGlocals *__gloc;  //!< limit(ss)-7: thread variables
  dword __stackAlign;       //!< limit(ss)-3: stack-to-data aligner.
};
#ifdef __IA32__
static __inline__ struct sysGlocals *getSysGlocals()
{
  struct sysGlocals *sg;
#ifdef __FLAT_STACK__
  asm /*volatile*/("xor %%ecx,%%ecx; mov %%ss,%%cx;"
	       "lsl %%ecx,%%eax;"
	       "mov -11(%%eax),%0":"=r"(sg): :"eax","ecx");
#else  /* SEGMENTED_STACKS */
  asm /*volatile*/("mov %%ss:0xfffffff4,%0":"=g"(sg));
#endif /* FLAT_STACKS */
  return sg;
}

static __inline__ kGlocals *getGlocals()
{
  kGlocals *g;
#ifdef __FLAT_STACK__
  // ds covers every stacks and the base address for SS and DS match.
  asm /*volatile*/("xor %%ecx,%%ecx; mov %%ss,%%cx;"
	       "lsl %%ecx,%%eax;"
	       "mov -7(%%eax),%0":"=r"(g): :"eax","ecx");
#else
  asm /*volatile*/("mov %%ss:0xfffffff8,%0":"=g"(g));
#endif /* FLAT_STACK */
  return g;
}
#endif /* IA32 */
#endif /* NO GLOCALS */
#endif
