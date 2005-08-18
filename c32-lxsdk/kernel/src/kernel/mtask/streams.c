#include <sys/global.h>
#include <mem/paging.h>
#include <mem/memmap.h>
#include <sys/ports.h>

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
  unsigned sread;        //!< data to be read (index in pages[])
  unsigned swrite;       //!< pages available for writing new data.
  unsigned eread;        //!< how far can we retrieve data to be read.
  unsigned status;
  kPort emitter,receiver;
  mmAddr_t *pages;   //!< points to an array holding all the pages
} ksBox;

//! the transcieving window
typedef struct ksWin {
  ksBox *pages;     //!< point to an array holding all the pages
  kProcess *owner;
  vaddr_t vaddr;    //!< where in this address space does the writing window stand
  unsigned size;    //!< how much pages do we have in the window
  unsigned mapped;     //!< and how much are currently valid.
} ksWin;


//! how many pages of data do we have to read ?
static unsigned _read_available(ksBox *box)
{
  if (box->eread < box->sread) 
    return box->size-(box->sread - box->eread);
  else return (box->sread - box->eread);
}

static unsigned _write_available(ksBox *box)
{
  if (box->sread < box->swrite)
    return box->size-(box->swrite - box->sread);
  else return (box->swrite - box->sread);
}


static kStatus _unmap_window(ksBox *box, ksWin *win)
{
  return pgSetMap(win->vaddr, win->vaddr + win->mapped*PG_SIZE, NULL, PGMAP_UNMAPPED);
}

#define PGLOCALTABLE(name, n, ary)  struct pgfListTable _##name##_tbl={nnb:-n, frames:ary, next:NULL}; struct pgfList* name=(struct pgfList*)&_##name##_tbl


// make sure the receiver window is mapping the pages it should be mapping.
/* the window's "mapped" field is used to know how much pages we can use.
 */
static kStatus _map_rwindow(ksBox *box, ksWin *win)
{
  if (box->sread + win->mapped < box->size) {
    PGLOCALTABLE(pl,win->mapped,box->pages+box->sread);
    /* the whole window use contiguous page numbers in the box */
    return pgSetMap(win->vaddr, win->vaddr + win->mapped*PG_SIZE, 
		    pl, PGMAP_READONLY);
  } else {
    unsigned split = box->size - box->sread;
    PGLOCALTABLE(plhi,split,box->pages+box->sread);
    PGLOCALTABLE(pllo,win->mapped - split,box->pages);
    /* we have to wrap around the array border */
    return pgSetMap(win->vaddr, win->vaddr + split*PG_SIZE, 
		    plhi, PGMAP_READONLY)
      &&   pgSetMap(win->vaddr + split*PG_SIZE, win->vaddr+ win->mapped*PG_SIZE,
		    pllo, PGMAP_READONLY);
  }

}

static kStatus _map_wwindow(ksBox *box, ksWin *win)
{
  if (box->swrite + win->mapped < box->size) {
    PGLOCALTABLE(pl,win->mapped,box->pages+box->swrite);
    /* the whole window use contiguous page numbers in the box */
    return pgSetMap(win->vaddr, win->vaddr + win->mapped*PG_SIZE,
		    pl, PGMAP_READWRITE);
  } else {
    unsigned split = box->size - box->swrite;
    PGLOCALTABLE(plhi,split,box->pages+box->swrite);
    PGLOCALTABLE(pllo,win->mapped - split,box->pages);
    /* we have to wrap around the array border */
    return pgSetMap(win->vaddr, win->vaddr + split*PG_SIZE, 
		    pllo, PGMAP_READWRITE) 
      &&   pgSetMap(win->vaddr + split*PG_SIZE, win->vaddr+ win->mapped*PG_SIZE,
		    plhi, PGMAP_READWRITE);
  }

}


//! load pages in the receiver window
/*! this method maps more pages to the receiver window, provided that
 * there is enough pages. The amount of pages effectively mapped is return
 * as argument. Note that asking for more pages than the window's size is 
 * an error. see ksWaitFor if you want blocking scheme. 
 */ 
unsigned ksCheck(ksBox *box, ksWin *win, mmPages_t nb)
{
  kSysLock(&box->changing);
  if (win->mapped + nb > win->size) {
    /* EPARAM : we're trying to check a too large area ... */
    seterrno(KERR_PARAM);
    return -1;
  }

  if ((box->eread >= box->sread) && (box->eread - box->sread < nb)) {
    /* ooops ... we're trying to check more page than available */
    nb = box->eread-box->sread;
  }
  if ((box->eread < box->sread) && (box->size - box->sread + box->eread < nb)) {
    /* same oops, but the receiving window crosses the wrap barrier */
    nb = box->size - box->sread + box->eread;
  }

  if (nb==0) return 0;
  win->mapped+=nb;
  kSysUnlock(&box->changing);
  _map_wwindow(box,win);

  return nb;
}

//! load pages in the receiver window and wait until they're available.
kStatus ksWaitFor(ksBox *box, ksWin *win, mmPages_t nb)
{
  if (win->mapped + nb > win->size) {
    seterrno(KERR_PARAM);
    return FAIL;
  }
  kSysLock(&box->changing);
  while (_read_available(box) < nb) {
    struct _Msg moredata;
    box->status|=KSBOX_NODATA;
    kpReceive(box->receiver,&moredata);
  }
  win->mapped+=nb;
  kSysUnlock(&box->changing);
  _map_wwindow(box,win);
  return SUCCESS;
}



//! expunge pages from a receiver window
/*! this method notifies the receiver window that the first _nb_ pages 
 *  it is currently mapping can be recycled. If the writing side is
 *  waiting for pages, ksDismiss will deliver a system message announcing
 *  the availability of new pages.
 */
unsigned ksDismiss(ksBox *box, ksWin *win, mmPages_t nb)
{
  if (win->mapped < nb || nb<1) {
    seterrno(KERR_PARAM);
    return -1;
  }

  /* slide the mapped pages by _nb_ (if any of them are left) */
  _unmap_window(box,win);
  win->mapped -= nb;
  _map_rwindow(box,win);
  box->sread+=nb;
  if (box->sread>box->size) box->sread -= box->size;

  if (box->status & KSBOX_STALLED) {
    struct _Msg morepages={};
    kpSend(box->emitter, &morepages);
  }
  return nb;
}


//! delivers pages to the other side
/*! This method notifies the receiver of more data in the queue.
 *  submitting new pages do not change the state of any window.
 */
kStatus ksSubmit(ksBox *box, ksWin *win, mmPages_t nb)
{
  if (win->mapped < nb || nb<1) {
    /* EPARAM: we're trying to submit more pages than mapped ...
     */
    seterrno(KERR_PARAM);
    return FAIL;
  }
  
  kSysLock(&box->changing);
  box->eread+=nb;
  if (box->eread > box->size) box->eread-=box->size;
  if (box->status & KSBOX_NODATA) {
    struct _Msg moredata={};
    kpSend(box->receiver, &moredata);
  }
  kSysUnlock(&box->changing);
  
  return SUCCESS;
}

//! make sure there is at least _nb_ pages  in the writing window.
/*! This automatically makes the writing window to be moved past the 
 *  already submitted pages.
 */
unsigned ksPrepare(ksBox *box, ksWin *win, mmPages_t nb)
{

  if (win->size < nb) {
    /* EPARAM: we're trying to prepare more page than window can hold.
     */
    seterrno(KERR_PARAM);
    return FAIL;
  }

  kSysLock(&box->changing);
  _unmap_window(box,win);
  box->swrite=box->eread+1;
  if (box->swrite > box->size) box->swrite-=box->size;

  while (_write_available(box)<nb) {
    struct _Msg morepages;
    kpReceive(box->receiver,&morepages);
  }
  win->size=nb;
  _map_wwindow(box,win);
  kSysUnlock(&box->changing);
  return SUCCESS;
}
