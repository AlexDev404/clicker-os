#ifndef __EINSTEIN_H
#define __EINSTEIN_H

#ifdef __OBSOLETE__
/* those macros are used to align absolutes addresses on a page limit
   (either the just-upper boundary or just-below)
   * -- this should now be a paging.h stuff ...
*/
#define PAGEGRAN 4096
#define alndn(x) (void*)(((dword)x)&~(PAGEGRAN-1))
#define alnup(x) (void*)((!((dword)x)&(PAGEGRAN-1))?(x):(alndn(x)+PAGEGRAN))
#endif


#error "using obsolete code"

#ifdef __IA32__

//! mask for keeping "Requested privilege level" field of a selector
#define IA_RPLMASK 0x0003
//! mask for extracting "table indicator" bit of a selector
#define IA_TIMASK  0x0004
//! mask for keeping "index" field of a selector
#define IA_SELECTORMASK 0xFFF8

typedef struct ia32TblReg {
  word limit;
  vaddr_t base __attribute__((packed));
} ia32TblReg;

extern ia32TblReg gdtr; //asm("gdtr");

#endif /* IA32 */
#endif /* einstein.h */
