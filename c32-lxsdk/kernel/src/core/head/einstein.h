#ifndef __EINSTEIN_H
#define __EINSTEIN_H

#ifndef __MEMOPS_H
extern void *code32a asm("code32a");
#endif
/* convert logical (relative to kernel segments) to absolute
   (relative to 0x0000000) pointer
*/
static
__inline__ void *l2a(void *p)
{
  return p+(int)code32a;
}

static
__inline__ void *a2l(void *p)
{
  return (void *)((int)p - (int)code32a);
}

/* those macros are used to align absolutes addresses on a page limit
   (either the just-upper boundary or just-below)
*/
#define PAGEGRAN 4096
#define alndn(x) (void*)(((dword)x)&~(PAGEGRAN-1))
#define alnup(x) (void*)((!((dword)x)&(PAGEGRAN-1))?(x):(alndn(x)+PAGEGRAN))

#ifdef __IA32__

//! mask for keeping "Requested privilege level" field of a selector
#define IA_RPLMASK 0x0003
//! mask for extracting "table indicator" bit of a selector
#define IA_TIMASK  0x0004
//! mask for keeping "index" field of a selector
#define IA_SELECTORMASK 0xFFF8

typedef struct ia32TblReg {
  word limit;
  void *base __attribute__((packed));
} ia32TblReg;

extern ia32TblReg gdtr asm("gdtr");

#endif /* IA32 */
#endif /* einstein.h */
