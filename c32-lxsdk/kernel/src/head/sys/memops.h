/*! ******************************************************************
 * \file memops.h                                                    *
 * \brief Memory manipulation macros.                                *
 **-----------------------------------------------------------------**
 ** memset(), memcpy(), memscan() and strlen() functions, inlined.  **
 ** IA32 and generic versions.                                      **
 **-----------------------------------------------------------------**
 ** initial release: PYPE -- 08/00 : IA32 specific                  **
 ** last debug:      PYPE -- 15.10.00: registers preserving         **
 **  02.10.05 -- make sure registers and memory spills are observed **
 ** last changes:    PYPE -- 12/09/00: generic version added.       **
 ** pype - 21.04.02  void fpoke so that C++ compilers don't complain**
 **      - 23.04.02  separating :: so that C++ ...                  **
 **      - 06.12.05  making memset & memcpy stdlib-compliant        **
 *********************************************************************/


#ifndef __MEMOPS_H
#define __MEMOPS_H

#define STRINGMAXLENGTH 65536
#undef memcpy
#undef memset
#undef strlen

/* we want a copy of those functions emitted in string.o 
 * so that we can link against gcc's generated code...
 */
#ifdef __STRING_C__
#define __STATIC
#else
#define __STATIC static
#endif

__STATIC void* memcpy(void* dest,const void* src, size_t n);
__STATIC void* memset(void* dest,int c,int n);
__STATIC void* memscan(const void* src,int c,int n);
__STATIC int strlen(const char *s);


//! absolute address for logical address 0 is stored in code32a.
#ifndef __KERNEL_API
extern void *code32a;// asm("code32a");
#else
#define code32a ((void*)&code32a__5ksyms)
extern void *code32a__5ksyms;
#endif


#ifdef __IA32__
/* Intel IA32 specific implementation */


//! reads a 32bits word located in sel:off (check your Intel Manuals)
/*! \note this function temporarily change the "Extended Segment" register
 */
__STATIC __inline__ dword peek(word sel,void *off)
{
  dword ret;
  asm("push %%es;mov %1,%%es;"
      "mov %%es:(%2),%0;"
      "pop %%es":"=r"(ret):"g"(sel),"r"(off));
  return ret;
}

//! writes a 32bits word located in sel:off (check your Intel Manuals)
/*! \note this function temporarily change the "Extended Segment" register
 */
__STATIC __inline__ void poke(word sel, void *off, dword v)
{
  asm("push %%es; mov %0,%%es;"
      "mov %2,%%es:(%1);"
      "pop %%es": :"g"(sel),"r"(off),"r"(v));
}

//! change the alternate segment register (FS)
/*! the previous FS content is returned for later restoring purpose.
 *  a complete use would be
 *  <code>
 *    word old_fs = fseg(new_fs)
 *    // fpeek and fpoke now operate on new_fs
 *    fseg(old_fs)
 *  </code>
 */
__STATIC __inline__ word fseg(word sel)
{
  word ret;
  asm ("mov %%fs,%0":"=g"(ret));
  asm volatile("mov %0,%%fs": :"mr"(sel));
  return ret;
}

//! write a 32bits word into the alternate segment.
__STATIC __inline__ void fpoke(void *off,dword v)
{
  asm("mov %0,%%fs:(%1)": :"r"(v),"r"(off));
}

//! reads a 32bits word from the alternate segment.
__STATIC __inline__ dword fpeek(void *off)
{
  dword ret;
  asm("mov %%fs:(%1),%0":"=r"(ret):"r"(off));
  return ret;
}



/*! copies N bytes of SRC to DEST (please, no overlap) */
__STATIC __inline__ void* memcpy(void* dest,const void* src, size_t n)
{
  asm volatile ("cld;rep;movsb":"=D"(dest),"=S"(src),"=c"(n)
		:"0"(dest),"1"(src),"2"(n):"memory");
  //  asm volatile ("": : :"%ecx","%edi","%esi","memory");
  return dest;
}

/*! sets N bytes of DEST to character C */
__STATIC __inline__ void* memset(void* dest,int c,int n)
{
  asm volatile("cld;rep;stosb":"=D"(dest),"=c"(n)
	       :"0"(dest),"1"(n),"a"(c)
	       :"memory");
  return dest;
  //  asm volatile("": : :"%edi","%ecx","memory");
}

/*! goes forward (a max of n positions) looking for character c in src) */
__STATIC __inline__ void* memscan(const void* src,int c,int n)
{
  void *ret;
  asm volatile("cld;repnz;scasb"
	       :"=D"(ret),"=c"(n)
	       :"0"(src),"a"(c),"1"(n));
  return ret;
}

//! reads the current data segment selector.
__STATIC
__inline__ word currsegment()
{
  word ret;
  asm volatile("mov %%ds,%0":"=a" (ret));
  return ret;
}


//! reads the current local descriptor table selector.
__STATIC
__inline__ word currtable()
{
  word ret;
  asm volatile("sldt %0":"=a" (ret));
  return ret;
}


#else  /* IA32 */
/* Generic Implementation */
__inline__ void* memcpy(void* dest,const void* src, size_t n)
{
  for (;n;n--) *(dst++)=*(src++);
  return dest;
}

__inline__ void* memset(void* dest,int c,int n)
{
  for (;n;n--) *(dst++)=c;
  return dest;
}

__inline__ void* memscan(const void* src,int c,int n)
{
  char *s;
  for(s=src;n && *s!=c;n--,c++);
}

#endif /* __IA32__ */

__inline__ int strlen(const char *s)
{
  return ((int)memscan(s,0,STRINGMAXLENGTH)-(int)s)-1;
}

#ifndef __STRING_H
#define __STRING_H
int strcmp(char *s1, char* s2);
int strncmp(char *s1,char *s2, int n);
char* strcpy(char *s1, char *s2);
#endif

#endif /* __MEMOPS_H */

