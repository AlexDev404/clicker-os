@plugin "symbols.pl"

#include <api/kernel.api>
#include <sys/global.h>

#include <sys/streams.h>
#include <mem/paging.h>
#include <mem/pgareas.h>
#include <sys/tracking.h>

/** this is now covered by ksCreateWindow().
 
vaddr_t _get_window(unsigned size)
{
  static moObject mo={&moStreamWindowClass};
  pgAreaInfo *area=pgaAlloc(NULL,size*PG_SIZE,NULL,&mo);
  if (area && pgaSize(area)==size*PG_SIZE) return pgaBase(area);
  else return INV_VADDR;
}
*/

kStatus init()
{
  kAction streams_test;
  /*  vaddr_t swin_va=_get_window(4);
      vaddr_t rwin_va=_get_window(4);*/
  ksBox *box=NULL;
  ksWin *rwin=NULL, *swin=NULL;
  int i;

  enter(DBINIT,"streams test");

  kSetAction(&streams_test, "kernel streams test");
  box=ksCreateBox(10);
  rwin=ksCreateWindow(4,KS_KERNELOWNED);
  swin=ksCreateWindow(4,KS_KERNELOWNED);
  kaStep("windows at %x(r) and %x(s)",rwin->vaddr,swin->vaddr);

  if (!box || !rwin || !swin) errkancel(0,"couldn't create a box");
  kaStep("box created at %x",box);

  if (!ksAttachReader(rwin,box,KPORT_INVALID)) 
    errkancel(0,"couldn't attach rwin %x to box %x",rwin, box);
  kaStep("receiver at %x using window @%x",rwin,rwin->vaddr);
  
  if (!ksAttachWriter(swin,box,KPORT_INVALID))
    errkancel(0,"couldn't attach swin %x to box %x",swin, box);
  kaStep("emitter  at %x using window @%x",swin,swin->vaddr);

  {
    char* sbuf=a2l(swin->vaddr);
    char* rbuf=a2l(rwin->vaddr);

    skiplevel=-1;
    DbPid=kCurrentTask();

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
	  kaStep("data mismatch (+0): '%s' <> '%s'",rbuf,"hello");
	if (strcmp(rbuf+PG_SIZE,"world")) 
	  kaStep("data mismatch (+0): '%s' <> '%s'",rbuf+PG_SIZE,"world");
	break;
      case 1:
	if (strcmp(rbuf," ^_^ ")) 
	  kaStep("data mismatch (+1): '%s' <> '%s'",rbuf," ^_^ ");
	if (strcmp(rbuf+PG_SIZE,"hello")) 
	  kaStep("data mismatch (+1): '%s' <> '%s'",rbuf+PG_SIZE,"hello");
	break;
      case 2:
	if (strcmp(rbuf,"world")) 
	  kaStep("data mismatch (+2): '%s' <> '%s'",rbuf,"world");
	if (strcmp(rbuf+PG_SIZE," ^_^ ")) 
	  kaStep("data mismatch (+2): '%s' <> '%s'",rbuf+PG_SIZE," ^_^ ");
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

  kaStep("done %i swaps with errno=%i [%i:%i:%i]",
	 i,errno,box->swrite,box->sread, box->eread);
  sign("done %i swaps with errno=%i [%i:%i:%i]",
       i,errno,box->swrite,box->sread, box->eread);
  anykey();
  kCompleteAction();
  return intleave((errno==0)?SUCCESS:FAIL);
}
