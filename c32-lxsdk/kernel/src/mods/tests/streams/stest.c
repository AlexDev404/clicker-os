@plugin "symbols.pl"

#include <api/kernel.api>
#include <sys/global.h>

#include <sys/streams.h>
#include <mem/paging.h>
#include <mem/pgareas.h>

vaddr_t _get_window(unsigned size)
{
  static moObject mo={&moDefaultClass};
  pgAreaInfo *area=pgaAlloc(NULL,size*PG_SIZE,NULL,&mo);
  if (area && pgaSize(area)==size*PG_SIZE) return pgaBase(area);
  else return INV_VADDR;
}


kStatus init()
{
  vaddr_t swin_va=_get_window(4);
  vaddr_t rwin_va=_get_window(4);
  ksBox *box;
  ksWin *rwin, *swin;
  log(KLOG_DEBUG,0,"windows at %x(r) and %x(s)",rwin_va,swin_va);
  box=ksCreateBox(12);

  log(KLOG_DEBUG,0,"box created at %x",box);
  if (!box) return FAIL;
  rwin=ksAttachReader(rwin_va,4,box,KPORT_INVALID);
  log(KLOG_DEBUG,0,"receiver at %x using window @%x",rwin,rwin->vaddr);
  if (!rwin) return FAIL;
  swin=ksAttachWriter(swin_va,4,box,KPORT_INVALID);
  log(KLOG_DEBUG,0,"emitter  at %x using window @%x",swin,swin->vaddr);
  if (!swin) return FAIL;
  return SUCCESS;
}
