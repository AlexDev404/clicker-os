/*************************************************************
 ** Interface to the LOST ZONE memory manager               **
 **---------------------------------------------------------**
 **                                                         **
 **   pype - 19.03.02 - Adapted to C version of lostzone    **
 *************************************************************/


#ifndef __MEM_LOSTZONE_H
#define __MEM_LOSTZONE_H

//! describe a free memory zone.
/*! all those zones are linked together on a big list. The list is partially
 *  sorted in terms of boxes (64K-wide memory areas), which reduces the amount
 *  of cells to be processed for each access.
 *  The access time to the LostZone list is thus dependent to the amount of 
 *  zones IN ONE box or to the amount of boxes rather than to the amount of 
 *  zones in the whole system (so it should be more scalable).
 */
typedef struct lzZone {
  kid32 magic;  //!< identifier - for debug purposes mainly.
  dword size;   //!< size of the free zone.
  struct lzZone *next; //!< access pointer
  struct lzZone *prev; //!< access pointer
} lzZone;


//! information stored about a box
/*! every box has its own 'entry point' which identifies the zone that
 *  directly precedes all the zones of this box.
 */
typedef struct lzBox {
  lzZone *first;
  dword max;
} lzBox;

typedef struct lzObject {
  lzZone first; //!< used to start the list of zones.
  word selector; //!< data selector where allocation takes place 
  word nbBoxes; //!< number of entries in box[]
  void *base; //!< address of the lowest zone managed (defines box[0])
  lzBox box[0];
} lzObject;

#define BOX_SIZE 65536
#define ZONE_GRAN 16


#define zoneInBox(z,i) (((((void*)z)-me->base)/BOX_SIZE)==i)
#define startBoxOf(z) (((void*)z)-me->base)/BOX_SIZE
#define endBoxOf(z) (((void*)z)-me->base+(z)->size)/BOX_SIZE


#define ZONE_MAGIC 0x54534f4c
#define ZONE_KMAGIC 0x2a2a2a2a

void *lzGet(lzObject *me, dword size);
lzZone* lzAdd(lzObject *me, void* pos, dword size);
lzObject* lzSetup(lzObject *setup, int box, dword base);
void lzKill(lzObject *me);

#ifndef __MEM_LOSTZONE_C
extern lzObject lzSystem;
#endif

#endif
