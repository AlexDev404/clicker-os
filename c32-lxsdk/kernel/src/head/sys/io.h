#ifndef __IO_H
#define __IO_H

#include <koLib/avlnode.h>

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


//! describe hardware resources for IO subsystem.
enum ioResourceClass {
  IO_INVALID, 
  IO_MEMORY, 
  IO_PORTS, 
  IO_DMACHANNEL, 
  IO_IRQCHANNEL,
  IO_MAXCLASSES,
};


typedef unsigned short io_port;
typedef unsigned io_addr;
typedef unsigned char io_channel;
typedef unsigned char io_interrupt;

#define IO_PORTS_DEF(l,h,o) {clss:IO_PORTS, owner:o, req:{ports:{lo:l, hi:h}}}

typedef struct ioResource {
  enum ioResourceClass clss; //!< describes the class of resource.
  int uid;  //!< key for the resource.
  struct ioOwner *owner; //!< the owner object.
  union {
    struct {
      io_port lo,hi;
    } ports;
    struct {
      io_addr lo,hi;
    } mem;
    io_channel dma;
    io_interrupt irq;
  } req;
} ioResource;
  
//! this is just a "holder" structure for storing references to ioResources in an AVL tree.
struct ioHolder {
  struct avlNode pointers;
  ioResource *res;
};

typedef struct ioOwner {
  void* object;
  kStatus (*release)(struct ioOwner *,struct ioResource*);
} ioOwner;
#endif
