#ifndef __CODE32A_H
#define __CODE32A_H
/**
 * Kernel-generation tools may be including ktypes, but they certainly do
 * *not* want to worry about vaddr_t-to-void* conversion.
 */
#ifndef __TOOLS__
#define NULL (void*)0L

//! a2l(INV_VADDR) == NULL
#define INV_VADDR ((vaddr_t)code32a)

// code32a is declared in memops.h

/* convert logical (relative to kernel segments) to absolute
   (relative to 0x0000000) pointer
*/
static __inline__ vaddr_t l2a(void *p)
{
  return (vaddr_t) ((char*)p+(unsigned)code32a);
}

static
__inline__ void *a2l(vaddr_t p)
{
  return (void *)(p - (dword)code32a);
}
#endif
#endif
