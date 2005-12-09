@plugin "symbols.pl","error.pl"

#include <sys/global.h>
#include <sys/kalloc.h>
#include <sys/tracking.h>
#include <mem/pgareas.h>
#include <sys/streams.h>

  //! how many pages of data do we have to read ?
  static unsigned _read_available(ksBox *box)
{
  if (box->eread < box->sread) 
    return box->size-(box->sread - box->eread);
  else /* includes box->eread == box->sread -> readable=0 */
    return (box->sread - box->eread);
}

static unsigned _write_available(ksBox *box)
{
  return box->writable;
}

static void _init_box(ksBox *box)
{
  box->swrite=0;
  box->writable=box->size;
  box->sread=0;
  box->eread=0;
  return;
}


static kStatus _unmap_window(ksBox *box, ksWin *win)
{
  kStatus ok;
  pgLockMap();
  ok=pgSetMap(win->vaddr, win->vaddr + win->mapped*PG_SIZE, NULL, PGMAP_UNMAPPED);
  pgUnlockMap();
  return ok;
}

#define PGLOCALTABLE(name, n, ary)  struct pgfListTable _##name##_tbl={nnb:-n, frames:ary, next:NULL}; struct pgfList* name=(struct pgfList*)&_##name##_tbl


// make sure the receiver window is mapping the pages it should be mapping.
/* the window's "mapped" field is used to know how much pages we can use.
 */
static kStatus _map_rwindow(ksBox *box, ksWin *win)
{
  kStatus ok=FAIL;
  pgLockMap();
  if (box->sread + win->mapped < box->size) {
    PGLOCALTABLE(pl,win->mapped,box->pages+box->sread);
    
    sign("map read single: |0..[%i..%i].%i.%i|",
	 box->sread,box->sread+win->mapped,box->eread,box->size);
    /* the whole window use contiguous page numbers in the box */
    ok=pgSetMap(win->vaddr, win->vaddr + win->mapped*PG_SIZE, 
		pl, PGMAP_READONLY);
  } else {
    unsigned split = box->size - box->sread;
    PGLOCALTABLE(plhi,split,box->pages+box->sread);
    PGLOCALTABLE(pllo,win->mapped - split,box->pages);

    sign("map read double: |0..%i]..[%i..%i| (box#%i, mapped#%i)",
	 box->sread+win->mapped%box->size, box->sread, split, box->size, win->mapped);

    /* we have to wrap around the array border */
    ok=pgSetMap(win->vaddr, win->vaddr + split*PG_SIZE, 
		plhi, PGMAP_READONLY)
    &&   pgSetMap(win->vaddr + split*PG_SIZE, win->vaddr+ win->mapped*PG_SIZE,
		  pllo, PGMAP_READONLY);
  }
  pgUnlockMap();
  sign(ok?"ok\n":"oops\n");
  return ok;
}

static kStatus _map_wwindow(ksBox *box, ksWin *win)
{
  kStatus ok=FAIL;
  pgLockMap();
  if (box->swrite + win->mapped < box->size) {
    PGLOCALTABLE(pl,win->mapped,box->pages+box->swrite);

    sign("map write single: |0..[%i..%i]..%i|",
	 box->swrite,box->swrite+win->mapped,box->size);
    /* the whole window use contiguous page numbers in the box */
    ok=pgSetMap(win->vaddr, win->vaddr + win->mapped*PG_SIZE,
		pl, PGMAP_READWRITE);
  } else {
    unsigned split = box->size - box->swrite;
    PGLOCALTABLE(plhi,split,box->pages+box->swrite);
    PGLOCALTABLE(pllo,win->mapped - split,box->pages);
    sign("map write double: |0..%i]..[%i+%i| (box#%i, mapped#%i)",
	 win->mapped-split, box->swrite, split, box->size, win->mapped);
    sign("\nplhi#%i pages, pllo#%i",pgListCount(plhi), pgListCount(pllo));
    /* we have to wrap around the array border */
    ok=pgSetMap(win->vaddr, win->vaddr + split*PG_SIZE, 
		plhi, PGMAP_READWRITE) 
      &&   pgSetMap(win->vaddr + split*PG_SIZE, win->vaddr+ win->mapped*PG_SIZE,
		    pllo, PGMAP_READWRITE);
  }
  pgUnlockMap();
  if (ok) sign("ok\n"); else sign("oops\n");
  return ok;
}

group "ksyms.events" {

  //! load pages in the receiver window
  /*! this method maps more pages to the receiver window, provided that
   * there is enough pages. The amount of pages effectively mapped is return
   * as argument. Note that asking for more pages than the window's size is 
   * an error. see ksWaitFor if you want blocking scheme. 
   */ 
  int public ksCheck(ksBox *box, ksWin *win, mmPages_t nb)
    {
      /* NOTE: only window stuff are checked here, so we don't need
       *  the lock on 'box->changing' 
       */
      if (win->mapped + nb > win->size) {
	seterrno(KERR_PARAM);
	return -1;
      }

      kSysLock(&box->changing);

      if ((box->eread >= box->sread) && (box->eread - box->sread < nb)) {
	/* ooops ... we're trying to check more page than available */
	nb = box->eread-box->sread;
      }
      if ((box->eread < box->sread) && (box->size - box->sread + box->eread < nb)) {
	/* same oops, but the receiving window crosses the wrap barrier */
	nb = box->size - box->sread + box->eread;
      }

      win->mapped+=nb;
      kSysUnlock(&box->changing);
      if (nb==0) return 0;
      _map_rwindow(box,win);

      return nb;
    }


  //! uses a collection of pre-existing pages and send them within the channel
  /*! the pages to be used are given at _replace_ and there are _nb_ of them.
   *  this call will identify their frame numbers and store them in the channel
   *  (they will be mapped by the window too). pages that have been removed 
   *  from the channel are returned to memmap service.
   *  Pages from the _replace_ area will become invalid after this call. 
   *  Each page will be probed first to ensure it's not swapped out or something.
   */
  int public ksImport(ksBox *box, ksWin *win, vaddr_t replace, mmPages_t nb)
    {
      mmAddr_t frames[nb];
      unsigned i;
     
      if (nb > win->size) {
	log(KLOG_ERROR,KERR_PARAM,"try to replace more than the window (%i>%i)",
	    nb,win->size);
	return -1;
      }

      pgLockMap();
      _unmap_window(box,win);

      {
	char* addr=a2l(replace);
	for(i=0;i<nb;i++,addr+=PG_SIZE) (void)(*addr);
      }

      pgGetMap(replace,replace+nb*PG_SIZE,frames);
      pgSetMap(replace,replace+nb*PG_SIZE,NULL,PGMAP_UNMAPPED);
      kSysLock(&box->changing);

      /*! \todo: this should only be possible if we have submitted all those pages,
       *  that is if current "swrite + win->mapped == eread".
       */

      for (i=0;i<nb;i++) {
	mmPage(box->pages[box->swrite+i],MM_FREE,MM_PAGED);
	box->pages[box->swrite+i]=frames[i];
      }
      _map_wwindow(box,win);
      kSysUnlock(&box->changing);
      pgUnlockMap();
      return nb;
    }
 


  //! load pages in the receiver window and wait until they're available.
  kStatus public ksWaitFor(ksBox *box, ksWin *win, mmPages_t nb)
    {
      if (win->mapped + nb > win->size) {
	seterrno(KERR_PARAM);
	return FAIL;
      }
      kSysLock(&box->changing);
      while (_read_available(box) < nb) {
	struct _Msg moredata;
	box->status|=KSBOX_NODATA;
	sign("kswaitfor: waiting for more data... (%i<%i)\n",_read_available(box),nb);
	kpReceive(box->receiver,&moredata);
      }
      win->mapped+=nb;
      kSysUnlock(&box->changing);
      _map_rwindow(box,win);
      return SUCCESS;
    }



  //! expunge pages from a receiver window
  /*! this method notifies the receiver window that the first _nb_ pages 
   *  it is currently mapping can be recycled. If the writing side is
   *  waiting for pages, ksDismiss will deliver a system message announcing
   *  the availability of new pages.
   */
  int public ksDismiss(ksBox *box, ksWin *win, mmPages_t nb)
    {
      if (win->mapped < nb || nb<1) {
	seterrno(KERR_PARAM);
	return -1;
      }
      kSysLock(&box->changing);
      /* slide the mapped pages by _nb_ (if any of them are left) */
      _unmap_window(box,win);
      win->mapped -= nb;
      _map_rwindow(box,win);
      box->sread+=nb;
      box->writable+=nb;
      if (box->sread>box->size) box->sread -= box->size;

      if (box->status & KSBOX_STALLED) {
	struct _Msg morepages={};
	box->status&=~KSBOX_STALLED;
	kpSend(box->emitter, &morepages);
      }
      kSysUnlock(&box->changing);
      return nb;
    }


  //! delivers pages to the other side
  /*! This method notifies the receiver of more data in the queue.
   *  submitting new pages do not change the state of any window.
   */
  kStatus public ksSubmit(ksBox *box, ksWin *win, mmPages_t nb)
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
	box->status&=~KSBOX_NODATA;
	kpSend(box->receiver, &moredata);
      }
      kSysUnlock(&box->changing);
  
      return SUCCESS;
    }

  //! make sure there is at least _nb_ pages  in the writing window.
  /*! This automatically makes the writing window to be moved past the 
   *  already submitted pages.
   */
  int public ksPrepare(ksBox *box, ksWin *win, mmPages_t advance, mmPages_t tomap)
    {

      {
	/** convert swrite and eread to a 'comparable' reference system */
	unsigned realend = (box->swrite<=box->eread)?box->eread:box->eread+box->size;
	if (box->swrite+advance > realend) {
	  log(KLOG_ERROR,KERR_PARAM,"try to advance (%i+%i) over readable limit (%i)",
	      box->swrite,advance, realend);
	  return -1;
	}
      }

      if (win->size < tomap) {
	/* EPARAM: we're trying to prepare more page than window can hold.
	 */
	errka(KERR_STREAM_WINSIZE,"required to use %x pages on window@%x that only has %x",
	      tomap,win,win->size);
	return -1;
      }

  

      kSysLock(&box->changing);
      _unmap_window(box,win);

      //! warning: assumes eread == first page you _cannot_ read.
      /*! this means sread==eread => channel is empty for the reader.
       */
      box->swrite=box->eread;
      if (box->swrite >= box->size) box->swrite-=box->size;
      box->writable-=advance;
      while (_write_available(box)<tomap) {
	struct _Msg morepages;
	box->status|=KSBOX_STALLED;
	if (!(box->status&KSBOX_HASRECEIVER)) {
	  log(KLOG_ERROR,KERR_STREAM_NORECEIVER,
	      "try to wait for available pages without receiver on stream@%x",box);
	  return -1;
	}
	sign("ksprepare: waiting for more pages... (%i<%i)\n",_write_available(box),tomap);
	kpReceive(box->receiver,&morepages);
      }
      win->mapped=tomap;

      _map_wwindow(box,win);
      kSysUnlock(&box->changing);
      return tomap;
    }

  //! create a box for a new stream.
  /*! the 'box' structure and the pool are co-located in kernel heap
   *  the pool is then filled with new MM_PAGED frames
   */
  ksBox* public ksCreateBox(mmPages_t poolsize)
    {
      ksBox *box=kalloc(KMEM_KERNEL,sizeof(*box)+poolsize*sizeof(mmAddr_t));
      pgfList *pl=mmAllocMulti(MM_PAGED, poolsize);
      int i;

      enter(DBEVENT,"kstream::createbox");
      if (!box) errka(KERR_PARAM,"no kernel memory for the %i-pool",poolsize);
      if (!pl) errka(0,"cannot allocate %i frames for to fill the pool",poolsize);
      sign("preparing pool status\n");
      box->pages=(mmAddr_t*)(box+1);
      box->status=0;
      box->emitter=NIL_KPORT;
      box->receiver=NIL_KPORT;
      box->size=poolsize;

      sign("filling pool structure\n");
      for (i=0;i<poolsize;i++)
	box->pages[i]=pgListNext(pl);

      _init_box(box);

      return xleave(box);
      @error {
	if (pl) mmList(pl,MM_FREE,MM_PAGED);
	if (box) kfree(box);
      }
    }



  /*
    @synchronizer<paging> as pgmap;
    @synchronizer<sys> as struct ksBox.changing;
  
    synchronized(box->changing) { ... }
  */
  /*! waits for a connexion request message on local kPort and
   *  attach the local window to the advertised box.
   */
  ksBox* public ksAccept(ksWin* win, kPort local, unsigned mode)
    {
      struct _Msg cx_req;
      struct ksBox *kb=NULL;
      kPort calling=kpReceive(local,&cx_req);
      if (cx_req.code==KSTR_CXREQUEST) {
	kb=(void*)cx_req.data[0];
	if (mode==KS_READER && ksAttachReader(win,kb,local)) {
	  cx_req.code=KSTR_CXACK;
	  kaStep("accepted writer connection from %x",calling);
	} else if (mode==KS_WRITER && ksAttachWriter(win,kb,local)) {
	  cx_req.code=KSTR_CXACK;
	  kaStep("accepted reader connection from %x",calling);
	} else {
	  cx_req.code=KSTR_CXRESET;
	  kb=NULL;
	}
	kpSend(calling,&cx_req);
      } else kaStep("received unexpected message %x",cx_req.code);
      return kb;
    }



  /*! create a new virtual area for a window and return a ksWin
   *  to that area.
   */
  ksWin* public ksCreateWindow(mmPages_t size)
    {
      static moObject mo={&moStreamWindowClass};
      ksWin *win=kalloc(KMEM_USER,sizeof(*win));
      pgAreaInfo *area;
      if (!win) return NULL;
      area=pgaAlloc(NULL,size*PG_SIZE,NULL,&mo);
      if (!area) {
	kfree(win); 
	return NULL;
      }
      win->vaddr=pgaBase(area);
      win->size=size;
      win->mapped=0;
      win->owner=getSysGlocals()->thread->pnfo;
      win->pages=NULL;
      return win;
    }



  /*!\todo: check there is not a reader attached already */
  kStatus public ksAttachReader(ksWin* reader, ksBox *box,kPort port)
    {

      //  ksWin *reader=kalloc(KMEM_USER,sizeof(*reader));
      int i;
  
      if (!reader) return FAIL;
      else {
	mmAddr_t frames[reader->size];
	vaddr_t va=reader->vaddr,upto=reader->vaddr+reader->size*PG_SIZE;
    
	pgLockMap();
	if (pgFilter(&va, upto,PGMAP_SYSTEM,0)<upto) {
	  log(KLOG_ERROR,KERR_PARAM,"we have system pages in window [%x .. %x]",reader->vaddr, upto);
	  //    kfree(reader);
	  return FAIL;
	} 
	va=reader->vaddr;
	pgGetMap(reader->vaddr,upto,frames);
    
	for(i=0;i<reader->size;i++) {
	  if (frames[i]!=MM_NOTFOUND) mmPage(frames[i],MM_FREE,MM_PAGED);
	}
    
	pgSetMap(reader->vaddr,upto,NULL,PGMAP_UNMAPPED);
	pgUnlockMap();
      }
  
      reader->pages=box;
      //  reader->owner=getSysGlocals()->thread->pnfo;
      //  reader->vaddr=where;
      //  reader->size=size;
      //  reader->mapped=0;
      kSysLock(&box->changing);
      box->status|=KSBOX_HASRECEIVER;
      box->receiver=port;
      kSysUnlock(&box->changing);
      return SUCCESS;
    }

  /* -- note: this is doing too much. creating the window is not part
   *    of 'attach' the window ... 
   */


  /*! \todo: check there is no writer attached already */
  kStatus public ksAttachWriter(ksWin* writer, ksBox *box,kPort port)
    {
  
      //  ksWin *writer=kalloc(KMEM_USER,sizeof(*writer));
      int i;
  
      if (!writer) return FAIL;
      else {
	mmAddr_t frames[writer->size];
	vaddr_t va=writer->vaddr,upto=writer->vaddr+writer->size*PG_SIZE;
    
	pgLockMap();
	if (pgFilter(&va, upto,PGMAP_SYSTEM,0)<upto) {
	  log(KLOG_ERROR,KERR_PARAM,"we have system pages in window [%x .. %x]",writer->vaddr, upto);
	  //    kfree(writer);
	  return FAIL;
	}
	if (pgFilter(&va, upto,PGMAP_READONLY,0)<upto) {
	  log(KLOG_ERROR,KERR_PARAM,"we have readonly pages in window [%x .. %x]",writer->vaddr, upto);
	  //kfree(writer);
	  return FAIL;
	}
	va=writer->vaddr;
	pgGetMap(writer->vaddr,upto,frames);
	
	for(i=0;i<writer->size;i++) {
	  if (frames[i]!=MM_NOTFOUND) mmPage(frames[i],MM_FREE,MM_PAGED);
	}
	
	pgSetMap(writer->vaddr,upto,NULL,PGMAP_UNMAPPED);
	pgUnlockMap();
      }
      writer->pages=box;
      //  writer->owner=getSysGlocals()->thread->pnfo;
      //  writer->vaddr=where;
      //  writer->size=size;
      //  writer->mapped=0;
      kSysLock(&box->changing);
      box->status|=KSBOX_HASEMITTER;
      box->emitter=port;
      kSysUnlock(&box->changing);
      return writer;
    }
}

group "system.moclass" {
  struct moClass export("stream") moStreamWindowClass = {
    pname:"kstream_window",
    size: sizeof(struct moClass),
    mode: MOCLASS_KREFERENCE,
    super: &moRootClass,
    handler: NULL,
    create: NULL,
    destroy: NULL,
  };
}
