#ifndef __KOLIB_LIST_H
#define __KOLIB_LIST_H

#include <mem/cellman.h>

typedef struct koList{
  struct koList *next;
  void *data;
} koList;

#ifndef __EXPORTS_C
extern struct cmControl *kolistCellProvider;


//! add an item at the head of a list and returns the new list
static __inline__
koList *lCons(void *item, koList* l)
{
  koList *me=kolistCellProvider->new(kolistCellProvider);
  me->next=l;
  me->data=item;
  return me;
}

//! destroy a whole list
static __inline__
void lDiscard(koList *l)
{
  koList *t;
  for (;l;l=t) {
    t=l->next;
    kolistCellProvider->free(kolistCellProvider,l);
  }
}

static __inline__
int lLength(koList *l)
{
  int i;
  for (i=0;l;l=l->next,i++);
  return i;
}

//! Removes an item out of a list
/*! we suppose there is only one reference to the item in the list
 */
static __inline__
koList *lRemove(koList *l,void *item)
{
  //  error("koList::remove not yet implemented");
}


//! access next item (cdr)
#define lCdr(x) x->next
//! access current item (KOLIST_ITEM_TYPE SHOULD BE DEFINED)
#define lCar(x) ((KOLIST_ITEM_TYPE)(x->data))
#endif

#endif
