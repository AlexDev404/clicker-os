#ifndef __IO_H
#define __IO_H

#include <koLib/avlnode.h>

//! macro for describing "out..." inline functions (regardless of arg size)
/*! "sname" is size-suffix to be used in the function name,
 */
#define __OUT(sname,intype) \
static __inline__ void out##sname (unsigned intype value, word port) { \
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
#define IO_MEMORY_DEF(l,h,o) {clss:IO_MEMORY, owner:o, req:{mem:{lo:l, hi:h}}}
#define IO_DMA_DEF(c,o) {clss:IO_DMACHANNEL, owner:o, req:{dma:c}}
#define IO_IRQ_DEF(i,o) {clss:IO_IRQCHANNEL, owner:o, req:{irq:i}}

//! declares a resource locked by some io driver.
/*! these resources are to be registered at system.io.<ioclass>.*
 *  consider using IO_<CLASS>_DEF(...) macros to declare them ;)
 */
typedef struct ioResource {
  enum ioResourceClass clss; //!< describes the class of resource.
  int uid;  //!< key for the resource.
  struct ioOwner *owner; //!< the owner object.
  union {
    //! locks a port range [lo..hi]. You can lock a single port with [x..x]
    struct {
      io_port lo,hi;
    } ports;
    //! locks a memory range [lo..hi[.
    struct {
      io_addr lo,hi;
    } mem;
    //! locks a given DMA channel
    io_channel dma;
    //! locks a hardware interrupt line.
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

enum ioError {
  KERR_IO_OK,
  //! attempt to use an inexistent device
  KERR_IO_NODEVICE=KERR_IOERROR, 
  //! attempt to use a device that isn't supported by any driver
  KERR_IO_NODRIVER,              
  //! attempt to remove a driver that has still devices attached.
  KERR_IO_DEVICESLEFT,
};
#endif
