#ifndef __IO_H
#define __IO_H

#include <koLib/avlnode.h>

//! macro for describing "out..." inline functions (regardless of arg size)
/*! "sname" is size-suffix to be used in the function name,
 */
#define __OUT(sname,intype) \
static __inline__ void out##sname (word port, unsigned intype value) { \
  asm volatile ("out" #sname " %0,%1":: "a" (value), "Nd" (port));\
}

#define __IN(sname,rettype) \
static __inline__ rettype in##sname (word port) {  \
  rettype ret; \
  asm volatile ("in" #sname " %1,%0": "=a" (ret) : "Nd" (port)); \
  return ret; \
}

__OUT(b,char);
__OUT(w,short);
__OUT(l,int);

__IN(b,unsigned char);
__IN(w,unsigned short);
__IN(l,unsigned int);

#endif
