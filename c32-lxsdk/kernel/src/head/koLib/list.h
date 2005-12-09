#ifndef __KOLIB_LIST_H
#define __KOLIB_LIST_H

/*************************************************************
 ** LISP-Like list manipulation macros.                     **
 ** These macro use the 'cellman' memory class to handle a  **
 ** pool of free koList structures.                         **
 **---------------------------------------------------------**
 ** Initial release : Pype -- somewhere in '2001            **
 ** Last change: Pype -- 26.11.03 -- new moclass.h          **
 *************************************************************/

#ifndef __EXPORTS_C
// see #include <mem/cellman.h>
struct cmObject;
void* cmNew(struct cmObject *me);
void cmFree(struct cmObject *me, void *cell);
#endif

typedef struct koList{
  struct koList *next;
  void *data;
} koList;

#ifndef __EXPORTS_C
extern struct cmObject *kolistCellProvider;

//! add an item at the head of a list and returns the new list
static __inline__
koList *lCons(void *item, koList* l)
{
  koList *me=(koList*)cmNew(kolistCellProvider);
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
    cmFree(kolistCellProvider,l);
  }
}

static __inline__
int lLength(koList *l)
{
  int i;
  for (i=0;l;l=l->next,i++);
  return i;
}

#ifdef __FAKE_LREMOVE__
//! Removes an item out of a list
/*! we suppose there is only one reference to the item in the list
 */
static __inline__
koList *lRemove(koList *l,void *item)
{
  //  error("koList::remove not yet implemented");
  return l;
}
#endif

//! access next item (cdr)
#define lCdr(x) x->next
//! access current item (KOLIST_ITEM_TYPE SHOULD BE DEFINED)
#define lCar(x) ((KOLIST_ITEM_TYPE)(x->data))
#define lxCar(type,x) ((type)(x->data))
#endif

#endif
