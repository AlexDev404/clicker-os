#ifndef __PGLIST_H
#define __PGLIST_H

typedef struct pgfList pgfList;

#include <mem/memmap.h>
#include <koLib/list.h>

// physical address arguments for address mapper services
/*! if the 'from' value is negative, then it should be interpreted as 
 *  the amount of entries in a table of values (the table itself being
 * addressed through 'to'. See pgFargTable structure for details).
 */
struct pgfList {
  mmAddr_t from;
  mmAddr_t to; //!< optional. if non null the frames [frame..to] are the argument;
  struct pgfList *next; //!< optional: if non nul, more frames follow at -> next.
};

//! frame list item consisting of a table of frames
/*! use this structure when pgfList.from<0.
 *  note that pgfListTable.nnb==0x80000000 is reserved for 'empty' item.
 */
typedef struct pgfListTable {
  int nnb; //!< 0 - the amount of frames stored in the table.
  mmAddr_t *frames;
  struct pgfList *next;
} pgfListTable;

//! returns the amount of frames described by pf (successors not included)
static inline int pgListCount(pgfList* pf)
{
  if (!pf || pf->from == 0x80000000) return 0;
  if (((int)pf->from) < 0) return -(int)pf->from;
  else return pf->to - pf->from;
}

//! returns the next unused frame in this frame list.
/*! note that this modifies the current farg item, so if you planned to keep
 * it untouched, copy it first and call next() on the copy.
 * When using a 'table' list item, the frames are returned in reverse table
 * order so that no pointer manipulation is required.
 */
static inline mmAddr_t pgListNext(pgfList* pg)
{
  mmAddr_t frm;
  if (((int)pg->from) <0) {
    pgfListTable *pff=(pgfListTable*)pg;
    sign("extracting #%i",1-pff->nnb);
    frm=pff->frames[-pff->nnb-1];
    if (!++pff->nnb) pff->nnb=0x80000000; // indicates an empty table.
  } else {
    frm=pg->from++;
  }
  return frm;
}

//! inserts a range of page frames to the list. use n=1 for single frames.
pgfList *pgListPush(pgfList *list, mmAddr_t frame, unsigned n);


//! insert a table of frames to a list
pgfList *pgListPushTbl(pgfList *list, mmAddr_t *data, unsigned n);
//! creates a compact element with items coming from a koList, which is then discarded.
pgfList *pgListPackTbl(pgfList *list, koList *frames);


#define PGHERELIST(f,t) (struct pgfList[]){{from:f, to:t, next:NULL}}
#define PGHERETABLE(n,ary) (struct pgfList*)(struct pgfListTable[]) {{nnb:-n, frames:ary, next:NULL}}
#define PGHERESINGLE(x) (struct pgfList[]){{from:x, to:x+1, next:NULL}}


//! done with a list of frames. Release it...
void pgListDrop(pgfList *list);
#endif
