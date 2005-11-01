@plugin "resource.pl","list.pl"

#include <sys/streams.h>

enum kernelStreamModes {
    KS_BUILDING=0, //!< if we want to attach to existing vaddr.
    KS_READER=1,
    KS_WRITER=2,
};

enum kernelReadStreamOps {
  KS_CHECK=1,
  KS_DISMISS=2,
  KS_PREPARE=4,
  KS_SUBMIT=8,
  KS_WAIT=16,
};

enum kernelWriteStreamOps {

}

vaddr_t _get_window(unsigned size)
{
  static moObject mo={&moStreamWindowClass};
  pgAreaInfo *area=pgaAlloc(NULL,size*PG_SIZE,NULL,&mo);
  if (area && pgaSize(area)==size*PG_SIZE) return pgaBase(area);
  else return INV_VADDR;
}

kPort _retrieve_port(unsigned port_resource_port)
{
   if (port_resource_port!=NIL_KPORT) {
   // locate the resource segment
   // check port_resource_port is a valid entry
   // check it is a PORT resource
   } else {
     return kpDefault();
   }
}


@resource kernelStream as "STRM" {
  
  private {
    kPort port;
    ksBox *box;
    ksWin *win;
    unsigned mode;
  }

  create(unsigned window_size, unsigned pool_size, unsigned rwmode
         unsigned slot) {
    vaddr_t win_va=INVL_VADDR;
    /* sizeup the window to an integer number of pages */
    if (window_size & PG_SIZE) window_size=(window_size & ~PG_SIZE)+PG_SIZE;

    if (pool_size & PG_SIZE) pool_size=(pool_size & ~PG_SIZE)+PG_SIZE;
    if (!(box=ksCreateBox(pool_size))) 
       errka(0,"unable to create a %iK stream box",pool_size/1024);

    mode=rwmode;

    if (mode) {
      if ((port=_retrieve_port(slot))==NIL_KPORT)
          errka(0,"unable to retrieve port from resource %i", slot);
      if ((win_va=_get_window(window_size))==INVL_VADDR)
          errka(0,"unable to create a %iK stream window",window_size/1024);
      
      if (mode==KS_READER) {  
        win=ksAttachReader(win_va,4,box,port);
        if (!win) errkancel(0,"couldn't attach rwin %x to box %x",win, box);
      } 
      if (mode==KS_WRITER) {
        win=ksAttachWriter(swin_va,4,box,port);
        if (!win) errkancel(0,"couldn't attach swin %x to box %x",win, box);
      }
    }
  }
}
