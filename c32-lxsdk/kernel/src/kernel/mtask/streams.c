
#include <mem/paging.h>
#include <mem/memmap.h>

enum ksBoxStatus {
  KSBOX_HASRECEIVER=1,
  KSBOX_HASEMITTER=2,
  KSBOX_STALLED=4,      //!< the emitter is waiting for more free pages.
  KSBOX_NODATA=8,       //!< the receiver is waiting for more data pages.
};

//! the emitter box
/*! \pre
 *                    v sread       v swrite
 *  [ . . . . . . . . # # # # # # # . . ]
 */
typedef struct ksBox {
  kMutex changing;   //!< just make sure nothing odd occurs, right ?
  mmPages_t size;    //!< how many pages are we playing with ?
  byte sread;        //!< data to be read (index in pages[])
  byte swrite;       //!< pages available for writing new data.
  byte status;
  kport emitter,receiver;
  mmAddr_t *pages;   //!< points to an array holding all the pages
} ksBox;

//! the transcieving window
typedef struct ksWin {
  ksBox *pages;     //!< point to an array holding all the pages
  kProcess *owner;
  vaddr_t vaddr;    //!< where in this address space does the writing window stand
  unsigned size;    //!< how large is the writing window
  unsigned end;     //!< and where do we have its end.
} ksWin;


//! how many pages of data do we have to read ?
static unsigned _read_available(ksBox *box)
{
  if (box->swrite < box->sread) 
    return box->size-(box->sread - box->swrite);
  else return (box->sread - box->swrite);
}

static unsigned _write_available(ksBox *box)
{
  if (box->sread < box->swrite)
    return box->size-(box->swrite - box->sread);
  else return (box->swrite - box->sread);
}



//! expunge pages from a receiver window
/*! this method notifies the receiver window that the first _nb_ pages 
 *  it is currently mapping can be recycled. If the writing side is
 *  waiting for pages, ksDismiss will deliver a system message announcing
 *  the availability of new pages.
 */
unsigned ksDismiss(ksBox *box, ksWin *win, mmPages_t nb)
{
  
  if (win->size < nb || nb<1) {
    /* EPARAM: we're trying to dismiss more than what's mapped !?
     */
  }

  /* slide the mapped pages by _nb_ (if any of them are left) */
  pgMap(win->vaddr, win->vaddr + win->size*PG_SIZE, NULL, PGMAP_UNMAP);
  win->size -= nb;
  
  if (box->sread + win->size < box->size) {
    /* the whole window use contiguous page numbers in the box */
    pgMap(win->vaddr, win->vaddr + win->size*PG_SIZE,
	  box->pages + box->sread, PGMAP_READONLY);
  } else {
    unsigned split = box->size - box->sread;
    /* we have to wrap around the array border */
    pgMap(win->vaddr, win->vaddr + split*PG_SIZE, 
	  box->pages+box->sread, PGMAP_READONLY);
    pgMap(win->vaddr + split*PG_SIZE, win->vaddr+ win->size*PG_SIZE,
	  box->pages, PGMAP_READONLY);
  }
  box->sread+=nb;
  if (box->status & KSBOX_STALLED) {
    struct _Msg morepages={};
    kpSend(box->emitter, &morepages);
  }
  return nb;
}



//! make sure there is at least _space_ bytes in the writing window.
/*! returns the offset of that space in the writing window
 *  check if we still have that space in the window. If not, gather
 *  more pages from the 'pool' and map them here.
 */
unsigned ksPrepare(ksBox *box, ksWin *win, unsigned space)
{
  enter(DBCOMM,"kstream::prepare");

  if (win->size - win->end >= space) {
    unsigned where=win->end;
    win->end=win->end+space;
    return intleave(where);
  }

  if (space>win->size) 
    errsign(KERR_STREAM_WINSIZE,"window (%i) too small for requested prepare size %i",win->size,space);
  if (space>box->size*PG_SIZE) 
    errsign(KERR_STREAM_BOXSIZE,"box (%i) too small for requested prepare size %i",box->size*PG_SIZE,space);

  ksysLock(box->changing);

  while (_write_available(box)*PG_SIZE < space) {
    struct _Msg morepages;
    sign("waiting for more pages free in box@%x (r=%i, w=%i, t=%i)",
	 box,_read_available(box), _write_available(box), box->size);
    box->status |= KSBOX_STALLED;
    // \SMP we should release box->changing
    kpReceive(box->emitter, &morepages);
    // \SMP we should lock box->changing again ...
  }


  if ((box->ewrite - box->eread)*PG_SIZE > space) {
    sign("sliding window to %i\n",box->eread);

    /** check if the 'end' is currently within a single page and move
     *  it at the start of the window if it's the case
     */
    if ((win->end % PG_SIZE) && (win->end / PG_SIZE)) {
      sign("sliding boundary page %x",box->pages[box->eread]);
      pgSetMap(win->vaddr, win->vaddr+PG_SIZE,box->pages[box->eread],PGMAP_READWRITE);
    }

    if ((
  }

  ksysUnlock(box->changing);

}
