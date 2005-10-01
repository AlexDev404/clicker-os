@plugin "symbols.pl"

#include <api/kernel.api>
#include <sys/global.h>

#include <sys/streams.h>
#include <mem/paging.h>
#include <mem/pgareas.h>

vaddr_t _get_window(unsigned size)
{
  static moObject mo={&moStreamWindowClass};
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
  int i;

  log(KLOG_DEBUG,0,"windows at %x(r) and %x(s)",rwin_va,swin_va);
  box=ksCreateBox(10);

  log(KLOG_DEBUG,0,"box created at %x",box);
  if (!box) return FAIL;
  rwin=ksAttachReader(rwin_va,4,box,KPORT_INVALID);
  log(KLOG_DEBUG,0,"receiver at %x using window @%x",rwin,rwin->vaddr);
  if (!rwin) return FAIL;
  swin=ksAttachWriter(swin_va,4,box,KPORT_INVALID);
  log(KLOG_DEBUG,0,"emitter  at %x using window @%x",swin,swin->vaddr);
  if (!swin) return FAIL;


  {
    char* sbuf=a2l(swin_va);
    char* rbuf=a2l(rwin_va);


    skiplevel=-1;
    DbPid=kCurrentTask();

    enter(DBINIT,"streams test");
    sign("ready to perform streams test @%x->@%x\n",swin->vaddr,rwin->vaddr);
    anykey();
    seterrno(0);
    for (i=0;i<16;i++) {
      if (ksPrepare(box, swin, i?3:0,3)!=3) break;
      sign("- prepared 3 pages @%x [%i:%i:%i]\n",swin->vaddr,
	   box->swrite,box->sread, box->eread);
      anykey();
      strcpy(sbuf,"hello");
      strcpy(sbuf+PG_SIZE,"world");
      strcpy(sbuf+PG_SIZE*2," ^_^ ");
      sign("- wrote data\n");
      anykey();
      if (!ksSubmit(box,swin,3)) break;
      sign("- submitted 3 pages: [%i:%i:%i]\n",
	   box->swrite,box->sread, box->eread);
      anykey();
      if (ksCheck(box,rwin,2)!=2) break;
      sign("- check'd 2 pages: [%i:%i:%i]\n",
	   box->swrite,box->sread, box->eread);
      anykey();

      switch (i%3) {
      case 0:
	if (strcmp(rbuf,"hello")) 
	  log(KLOG_ERROR,0,"data mismatch (+0): '%s' <> '%s'",rbuf,"hello");
	if (strcmp(rbuf+PG_SIZE,"world")) 
	  log(KLOG_ERROR,0,"data mismatch (+0): '%s' <> '%s'",rbuf+PG_SIZE,"world");
	break;
      case 1:
	if (strcmp(rbuf," ^_^ ")) 
	  log(KLOG_ERROR,0,"data mismatch (+1): '%s' <> '%s'",rbuf," ^_^ ");
	if (strcmp(rbuf+PG_SIZE,"hello")) 
	  log(KLOG_ERROR,0,"data mismatch (+1): '%s' <> '%s'",rbuf+PG_SIZE,"hello");
	break;
      case 2:
	if (strcmp(rbuf,"world")) 
	  log(KLOG_ERROR,0,"data mismatch (+2): '%s' <> '%s'",rbuf,"world");
	if (strcmp(rbuf+PG_SIZE," ^_^ ")) 
	  log(KLOG_ERROR,0,"data mismatch (+2): '%s' <> '%s'",rbuf+PG_SIZE," ^_^ ");
	break;
      }
      sign("- data read ok\n");
      anykey();

      
      if (ksDismiss(box,rwin,2)!=2) break;
      sign("- dismissed 2 pages: [%i:%i:%i]\n",
	   box->swrite,box->sread, box->eread);
      anykey();

    }
  }

  log(KLOG_DEBUG,0,"done %i swaps with errno=%i [%i:%i:%i]",
      i,errno,box->swrite,box->sread, box->eread);
  sign("done %i swaps with errno=%i [%i:%i:%i]",
       i,errno,box->swrite,box->sread, box->eread);
  anykey();
  return intleave((errno==0)?SUCCESS:FAIL);
}
