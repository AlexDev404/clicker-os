/*****************************************************************************
 ** Initial release : pype - 03.04.01                                       **
 ****************************************************************************/
#ifndef __MEM_STACK_H
#define __MEM_STACK_H

//#include <mem/memobj.h>
#include <mem/moclass.h>
#include <mem/pgareas.h>
#include <sys/kalloc.h>

typedef struct stkClass {
  moClass _;
} stkClass;

#define STK_MAGIC "stack"

//! structure of parameters for building new stacks
typedef struct stkInit {
  int size;    //!< size of memory covered 
  int minsize; //!< minimal size in pages
  word dataseg; //!< segment used for stack alignment
  word ldt;     //!< segments table where the selector should reside
  byte dpl;    //!< stack DPL (IATYPE_DPLx)
  byte flags;  //!< extra informations

  moObject *pool; //!< uses a specific pool to alloc pages.
} stkInit;

//! placer la pile dans la r,Ai(Bgion du microkernel.
#define STAK_MICROKERNEL 1

typedef struct stkObject {
  stkClass *_class;
  pgAreaInfo *area;
  word selector;
  word ldt;
  vaddr_t base;
  dword size;
} stkObject;



//! Initialisation structure for a system-stack.
/*! For compatibility purposes, the stkInit and systkInit structures are
 *  identical. However, dpl, dataseg and minsize fields are ignored in 
 *  SSTK constructor.
 */
typedef struct stkInit systkInit;
#ifdef __OBSOLETE__
struct stkVtable {
	struct pgCluster *cluster;
};
#endif
#define stkGetSelector(object) (((stkObject*)object)->selector)
#define stkCluster(class) ((struct stkVtable*)(class->vtable))->cluster
#endif
