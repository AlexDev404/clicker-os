
mmPages_t pgCountInit();
kStatus pageFrameViewerInit(int counters);
kStatus pageFrameViewerTest();
kStatus spaceInit();

typedef struct pgTable {
  //  pgSpace *space; -- no longer used
  ushort idx;     // for printing purpose only
  ushort free;    // massively used
  ushort single;  // mainly used in _*_single() helper functions.
  pgEntry *datas; // massively used.
} pgTable;


//--------------------------------------------------------------------
//! allocates a zone of _size_ pages
/*! returns the number of the zone's first page or -1 if no zone is 
 *  available
 *///-----------------------------------------------------------------
dword pgGetZone(pgTable* tbl, int size);

//------------------------------------------------------------------
//! frees a memory zone
/*! physical pages are freed. If some page have been swapped, the 
 *  memory object has to declare them free to the swapper before
 *  calling this function.
 *  If some pages have physical memory attached but marked as 
 *  not-present, they'll be ignored by this funcion (and thus 
 *  physical memory got lost :(
 *///---------------------------------------------------------------
kStatus pgFreeZone(pgTable *tbl, dword idx, int size);
