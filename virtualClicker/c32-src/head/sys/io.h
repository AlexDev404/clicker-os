#ifndef __IO_H
#define __IO_H

//! macro for describing "out..." inline functions (regardless of arg size)
/*! "sname" is size-suffix to be used in the function name,
    "sins" is the suffix for the instruction 
 */
#define __OUT(sname,sins,intype) \
static __inline__ void out##sname (unsigned intype value, word port) { \
  asm volatile ("out" #sname " %0,%1":: "a" (value), "Nd" (port));\
}

#define __IN(sname,sins,rettype) \
static __inline__ rettype in##sname (word port) {  \
  rettype ret; \
  asm volatile ("in" #sname " %1,%0": "=a" (ret) : "Nd" (port)); \
  return ret; \
}

__OUT(b,"b",char);
__OUT(w,"w",short);
__OUT(l,,int);

__IN(b,"b",unsigned char);
__IN(w,"w",unsigned short);
__IN(l,,unsigned int);
#endif