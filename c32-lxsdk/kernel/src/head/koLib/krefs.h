/**** krefs.h *******************************************
 ** Status:    koLib class -- generic                  **
 ** Name:      kRefTable                               **
 **----------------------------------------------------**
 ** But:  allow the validation of addresses belonging  **
 **       ti a set. We assume that adding/removing an  **
 **       address is less frequent that checking it.    *
 ********************************************************/

#ifndef __KREFS_H
#define __KREFS_H

#include <sys/kalloc.h>
//! table of references
/*! that structure should be able to store/remove addresses from
 *  the list of references it maintains and to quickly (O(1)) check
 *  if a given address belongs to the set or not.
 *  Mainly used by cmControl structure (cell allocator)
 */
typedef struct kRefTable_object {
  unsigned nb;          //!< how much addresses are valid
  unsigned free;        //!< how much solts are still available
  unsigned **data;       //!< effective datas
  byte flags;       //!< allow/disallow some internal operations
} kRefTable;

enum kRefTableFlags {
  KRT_FROZEN=1,  //!< don't accept new elements
  KRT_NORESIZE=2,//!< don't attempt to resize the data[] array
};



#define KRT_INITSIZE 16
#define KRT_MINSIZE 4
#define KRT_MEMFLAGS KMEM_KERNEL
//! check if x belongs to t.
/*! we assume x is an int pointer and is willing to devote 32 bits
 *  for identification purpose.
 */
static __inline__
kStatus krtCheck(kRefTable *t,unsigned *x)
{
  return ((*x < t->nb) && t->data[*x]==x);
}

//! looks up the table for a given id and return the associated address.
static __inline__
void* krtLookup(kRefTable *t, unsigned id)
{
  return (id < t->nb)?t->data[id]:NULL;
}

kStatus krtNew(kRefTable *me);
void krtKill(kRefTable *me);
unsigned krtRegister(kRefTable *me,unsigned *addr);
kStatus krtUnregister(kRefTable *me,unsigned *addr);
kStatus krtReplace(kRefTable *me, unsigned *addr, unsigned n);
#endif /* krefs.h */
