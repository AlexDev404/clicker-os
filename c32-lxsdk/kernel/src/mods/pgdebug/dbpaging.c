/* -- slang -- */

/***********************************************************
 ** Displays informations about address spaces            **
 **-------------------------------------------------------**
 ** Mainly, you got a pannel the map of a table/directory **
 ** of pages. One ascii is associated to each entry of the**
 ** item viewed, indicated the status of that entry.      **
 ** you can navigate in the map with arrows key.          **
 ** [ENTER] = enters a page table / show the page content **
 ** [HOME]  = back to the page directory                  **
 ** [END]   = compare the last showed page with the current*
 ** Once in page view mode, you can navigate the page with**
 ** [PGUP] & [PGDN], or restore the display with [ENTER]  **
 **-------------------------------------------------------**
 ** note: a mrHyde job helps reading pages at remote proc **
 **       however, it's a NOWAIT job, so it's send&pray   **
 **-------------------------------------------------------**
 ** TODO : true support of multiple address spaces        **
 **        (for now, we must wait that the Interrupt fall **
 **         when the "good" task is running :(            **
 **-------------------------------------------------------**
 ** Initial release : pype - about march 2001             **
 ** Last changes :                                        **
 ** Pype - ??.05.01 - turns it into a module              **
 ** Pype - 06.08.01 - add the "page view" and "page cmp"  **
 ** Last debugs  :                                        **
 ** Pype - 09.08.01 - replaced some a2l(pdbr) by space->dir*
 ** Pype - 12.01.04 - display adjusted to new paging.     **
 ***********************************************************/


#define __SYS__SHOWINFO_BASIC_PREFIX(x) nfo##x
#define __DISPLAY_BOX_PREFIX(x) print##x

#include <api/kernel.api>
#include <sys/global.h>
#include <api/display.api>

#include <mem/paging.h>
#include <mem/pgareas.h>
//#include <einstein.h>
#include <slang.h>


pgSpace *space;

client("sys.showinfo","basic") nfoClient;
client("display","box") printClient;

symbols group("ksyms")
     export("dbPagingExtra") nfoDisplayCallback *extraDisplay=NULL;
     export("dbPagingSetSpace")

     void dbPagingSetSpace(pgSpace *s) {
       space = s;
     }
//     import("procPostJob") postjobType *procPostJob;
//     import("procRegisterJob") regjobType* procRegisterJob;

end
end

char stored_key;
#include "rmihelp.h"

dword pdbr_copy;
dword  pde_selected;
dword  pte_selected;




#ifdef __USE_PAGER2__
/* so far, SLANG don't recognize #ifdef commands, so please comment
 * this command out if you plan to use DEBUG module before PAGER2
 * is loaded .
 */
//client("sys.paging","frameViewer") frameViewerClient;
#endif



#define pgMapPtrs(x,y) (void*)pgMap(x,y)
#ifdef __USE_XMAPPING__
//! get an alias on a page that covers linear address in space.
/*! we simulate the paging process in software by the mean of
 *  the PageFrameViewer tool ...
 *  WARNING : if the structure you want to access has references or
 *  crosses a page boundary, ... well ...  you have to process it
 *  yourself. Here, we just get ONE page ...
 */
void *xMapPage(pgSpace *space, dword linear)
{
  pgEntry *directory=NULL;
  pgEntry *pagetable=NULL;
  void *page=NULL;

  enter(DBPAGING,"dbpager::xmap");

  sign("mapping directory %x...\n",space->pdbr_copy);
  directory=pgMapPtrs(1,space->pdbr_copy/PG_SIZE);
  if (!directory) goto fail;

  sign("mapping table %i...\n",linear/(PG_SIZE*PG_TBL_ENTRIES));
  pagetable=pgMapPtrs(1,
	    directory[linear/(PG_SIZE*PG_TBL_ENTRIES)].ia.frame_addr);
  if (!pagetable) goto fail;

  sign("mapping page %i...\n",(linear/PG_SIZE)%PG_TBL_ENTRIES);
  page=pgMapPtrs(1,pagetable[(linear/PG_SIZE)%PG_TBL_ENTRIES].ia.frame_addr);

fail:
  if (pagetable) pgUnmap(1,(dword)pagetable);
  if (directory) pgUnmap(1,(dword)directory);
  return xleave(void*,page+(linear%PG_SIZE));
}

#endif

char *pageType[]={
  "unknown  ----",  // 0000
  "present  P--*",  // 0001
  "free     -F--",   // 0010
  "writable PW--",   // 0011
  "on disk  --D*",   // 0100
  "user     P-U*",   // 0101
  "freehead -FH-",   // 0110
  "user wrt PWU*",   // 0111
  "autozero ---Z",  // 1000
  "present  P--*",  // 1001
  "freetail -F-T",   // 1010
  "writable PW-*",   // 1011
  "on disk  --D*",   // 1100
  "user     P-U*",   // 1101
  "single   -FHT",   // 1110
  "user wrt PWU*",   // 1111
};

char *clone_mode[]={"cs","sh","cp","kl"};
byte datas[PG_TBL_ENTRIES];

dspArea table_shower={
  data:&datas, basetype:DA_ASCII, datasize:1,
  x:2, y:3, nbrows:16, nbcols:64, colpad:0,
  color:YELLOW
};

int rmijob=0;


void show_page(console *con,char k);
void show_two_pages(console *con,char k);


void dbpgDetails(console *con,pgEntry *e)
{
  int i;

  enter(DBMISC|DBNFO|DBSUB,"dbPaging::details");
  kprintc(con,"%C",CON_GOTO(2,20));
  for (i=2;i<78;i++) kprintc(con," ");
  kprintc(con,"%C",CON_GOTO(2,21));
  for (i=2;i<78;i++) kprintc(con," ");
  kprintc(con,"%C",CON_GOTO(2,22));
  for (i=2;i<78;i++) kprintc(con," ");

  kprintc(con,"%Ctype = %s (%x)",CON_GOTO(2,20),pageType[e->ia.flags&15],
	  e->raw);
  if (pgIsPresent((*e))) {
    kprintc(con,"%C avl = %1x, access=%c%c, addr = %x",
	    CON_GOTO(2,21),e->ia.avl,
	    e->ia.flags&PG_ACCESSED?'a':'-',
	    e->ia.flags&PG_DIRTY?'d':'-',
	    pgAddress((*e)));
  } else {
    switch(e->h.flags&(PG_HEAD|PG_TAIL)) {
    case PG_HEAD:
      kprintc(con,"%Cnext = %4x, prev= %4x, class=%2i, first=%c",
	      CON_GOTO(2,21),e->h.next,e->h.prev,e->h.magn,
	      (e->h.classhead)?'Y':'N');
      kprintc(con,"%Cextra: size=%4x, bigger=%4x",
	      CON_GOTO(2,22),(e+1)->x.size,
	      e->h.extra[0].bigger);
      break;
    case PG_TAIL:
      kprintc(con,"%C head @ %4x",CON_GOTO(2,21),e->t.head);
      break;
    case PG_HEAD|PG_TAIL:
      kprintc(con,"%Cnext = %4x, prev= %4x, class=%2x, first=%c",
	      CON_GOTO(2,21),e->h.next,e->h.prev,e->h.magn,
	      (e->h.classhead)?'Y':'N');
      break;
    default:
      kprintc(con,"%C -- cannot dump %x",CON_GOTO(2,22),e->raw);
      break;
    }
  }
  leave();
}

//! Displays a given table
void dbpgShowTable(console *con,pgEntry *mapped, int selected)
{
  int i;
  enter(DBMISC|DBSUB|DBNFO,"dbPaging::showTable");
  for (i=0;i<PG_TBL_ENTRIES;i++) {
    if (pgIsPresent(mapped[i])) {
      switch(mapped[i].ia.flags&(PG_ACCESSED|PG_DIRTY)) {
      case PG_ACCESSED|PG_DIRTY:datas[i]=178;break;
      case PG_ACCESSED:datas[i]=177;break;
      case 0:datas[i]=176;break;
    }}
    else {
      switch(mapped[i].h.flags) {
      case PG_FREE: datas[i]=250;break;
      case PG_FREE|PG_HEAD: datas[i]='[';break;
      case PG_FREE|PG_TAIL: datas[i]=']';break;
      case PG_FREE|PG_HEAD|PG_TAIL: datas[i]='P';break;
      case PG_DISK: datas[i]='D';break;
      case PG_ZERO: datas[i]='0';break;
      case 0: datas[i]='-';break;
      default: datas[i]='?';break;
      }
    }
  }
  datas[selected]=240;
  print_area(con,table_shower);
  kprintc(con,"%C",CON_COLOR(LGREY,BLACK));
  dbpgDetails(con,&(mapped[selected]));
  leave();
}

void map_draw(console *con)
{
  //  char *classname;
  //  moClass *class;
  enter(DBMISC|DBNFO,"paging_draw");
  /**/
  pdbr_copy=space->pdbr_copy;
  /**/
  kprintc(con,"@%x",CON_GOTO(67,4),space);
  kprintc(con,"%CCR3=%x",CON_GOTO(67,5),pdbr_copy);
  dbpgShowTable(con,space->directory,pde_selected);
  kprintc(con,"%Clo: %x",CON_GOTO(67,6),
	  pde_selected<<22);
  kprintc(con,"%Chi: %x",CON_GOTO(67,7),
	  (pde_selected<<22)+0x003fffff);

  kprintc(con,"%C%CCR2=%x",CON_COLOR(LGREY,BLACK),
	  CON_GOTO(67,8),pgGetPageFaultAddress());
  if (space == pgCurrSpace()) {
    /*    
	  if (class=pgCurrSpace()->infos[pde_selected].moClass) {
	  classname=(char*)&(class->id);
	  kprintc(con,"%Chost: %c%c%c%c",CON_GOTO(67,10),
	  classname[0],classname[1],classname[2],classname[3]);
	  kprintc(con,"%C @  %x",CON_GOTO(67,11),class);
	  kprintc(con,"%Chnd=%x",CON_GOTO(67,12),class->handler);
	  } else {
	  kprintc(con,"%Chost: ----%Chnd=--------",CON_GOTO(67,10),CON_GOTO(67,12));
	  }*/
  }
  leave();
}

void map_refresh(console* con, char k)
{
  map_draw(con);
}

void map_move(console* con, char k)
{
  switch(k) {
  case sc(MVUP):
    pde_selected-=64;break;
  case sc(MVDN):
    pde_selected+=64;break;
  case sc(MVLF):
    pde_selected--;break;
  case sc(MVRG):
    pde_selected++;break;
  }
  pde_selected=pde_selected%PG_TBL_ENTRIES;
  map_draw(con);
}

void dbPaging_map(console *con);
void dbPaging_table(console *con);


void to_table(console* con, char k)
{
  dbPaging_table(con);
}
void to_map(console* con, char k)
{
  dbPaging_map(con);
}


declare_rmi_console_and_char(map_refresh);
declare_rmi_console_and_char(map_move);
declare_rmi_console_and_char(to_table);


//! Displays the page directory content.
void dbPaging_map(console *con)
{
  enter(DBMISC|DBNFO,"dbpaging::Map");
  print_box(con,0,2,80,22,bigBox);
  print_hline(con,0,19,80,199,182,196);
  print_vline(con,66,2,17,209,193,179);
  kprintc(con,"%CDirectory",CON_GOTO(67,3));
  map_draw(con);
  nfo_setAction(sc(HOME),__map_refresh);
  nfo_setAction(sc(MVUP),__map_move);
  nfo_setAction(sc(MVDN),__map_move);
  nfo_setAction(sc(MVLF),__map_move);
  nfo_setAction(sc(MVRG),__map_move);
  nfo_setAction(sc(ENTER),__to_table);
  leave();
}

declare_rmi_console_and_char(show_page);
declare_rmi_console_and_char(show_two_pages);

void table_draw(console *con)
{
  //  moClass *class;
  pgEntry map=space->directory[pde_selected];
  kprintc(con,"%C%x",CON_GOTO(67,4),pde_selected);
  if (pgIsPresent(map)) {
  dbpgShowTable(con,(pgEntry*)a2l((0xFF800000+(pde_selected<<12))),
		pte_selected);
  nfo_setAction(sc(ENTER),__show_page);
  nfo_setAction(sc(END),__show_two_pages);
  }
  else kprintc(con,"%C%C -- table not present --",
		CON_GOTO(20,12),CON_COLOR(WHITE,BLACK));
  kprintc(con,"%C%C--this map--",CON_COLOR(LGREY,BLACK),CON_GOTO(67,5));
  kprintc(con,"%Clo: %x",CON_GOTO(67,6),
	  pde_selected<<22);
  kprintc(con,"%Chi: %x",CON_GOTO(67,7),
	  (pde_selected<<22)+0x003fffff);

  kprintc(con,"%C-zoom page-",CON_GOTO(67,9));
  kprintc(con,"%Clo: %x",CON_GOTO(67,10),
	  (pde_selected<<22)+(pte_selected<<12));
  kprintc(con,"%Chi: %x",CON_GOTO(67,11),
	  (pde_selected<<22)+(pte_selected<<12)+0xfff);
  kprintc(con,"%Cmap@%x",CON_GOTO(67,13), pgAddress(map));

  kprintc(con,"%CAS@ %x",CON_GOTO(67,15),space);
  
  if (pgCurrSpace()==space) {
    moObject *owner=pgaLookup(NULL,(pte_selected<<12)|(pde_selected<<22))->owner;
    kprintc(con,"%C         %Cmc=%s%Cmo= %x",
	    CON_GOTO(70,16),
	    CON_GOTO(67,16),(owner->_class)?owner->_class->pname:"unknown",
	    CON_GOTO(67,17),owner);
  }

  /*  kprintc(con,"%Cmo= %x%Cfr= %x%Csg= %x",
      CON_GOTO(67,16),space->infos[pde_selected].moClass,
      CON_GOTO(67,17),space->infos[pde_selected].free,
      CON_GOTO(67,18),space->infos[pde_selected].single);
  */
  /*  if (class=space->infos[pde_selected].moClass)
      {
      int fl=class->flags;
      
      kprintc(con,"%C%c%c%c%c: %c%c%c%c",
      CON_GOTO(67,19),class->id.name[0],class->id.name[1],
      class->id.name[2],class->id.name[3],
      (fl&MO_HOSTED)?'h':'-',
      (fl&MO_KERNEL)?'k':'-',
      (fl&MO_HANDLE_ZERO)?'0':'-',
      (fl&MO_HANDLE_COPY)?'C':'-');
      kprintc(con,"%Cmode=%s",CON_GOTO(67,20),
      clone_mode[(fl&MO_CLONE_MASK)>>4]);
      }
  */
}

void table_refresh(console *con, char k)
{
  table_draw(con);
}

void table_move(console *con,char k)
{
  switch(k) {
  case sc(MVUP):
    pte_selected-=64;break;
  case sc(MVDN):
    pte_selected+=64;break;
  case sc(MVLF):
    pte_selected--;break;
  case sc(MVRG):
    pte_selected++;break;
  }
  pte_selected=pte_selected%PG_TBL_ENTRIES;
  table_draw(con);
}

dword page_start;
dword second_page_start;
dword page_displayed;

void display_content(console *con, int start, int x)
{
  struct dspArea hex_view={
	data:a2l(start),
	DA_BYTE,x:x,y:4,nbrows:16,nbcols:8,
	datasize:1,colpad:1,color:LGREY
  };
  struct dspArea ascii_view={
	data:a2l(start),
	DA_ASCII,x:x+24,y:4,nbrows:16,nbcols:8,
	datasize:1,colpad:0,color:LGREY
  };

  print_box(con,x-2,3,36,18,bigBox);
  kprintc(con,"%C%x - %x",CON_GOTO(x-1,3),start,start+127);

  print_area(con,hex_view);
  print_area(con,ascii_view);
}

void leave_zoom(console *con,char k)
{
  dbPaging_table(con);
}

void zoom_down(console *con,char k)
{
  page_start=(page_start&0xfffff000)+((page_start+128)&0xfff);
  if (page_displayed==1) {
	display_content(con,page_start,25);
  } else {
	second_page_start=(second_page_start&0xfffff000)+
		((second_page_start+128)&0xfff);
	display_content(con,page_start,3);
	display_content(con,second_page_start,41);
  }
}

void zoom_up(console *con,char k)
{
  page_start=(page_start&0xfffff000)+((page_start-128)&0xfff);
  if (page_displayed==1) {
	display_content(con,page_start,25);
  } else {
	second_page_start=(second_page_start&0xfffff000)+
		((second_page_start-128)&0xfff);
	display_content(con,page_start,3);
	display_content(con,second_page_start,41);
  }
}

declare_rmi_console_and_char(leave_zoom);
declare_rmi_console_and_char(zoom_up);
declare_rmi_console_and_char(zoom_down);

void show_page(console *con,char k)
{
  pgEntry *this_page;
  enter(DBPAGING|DBNFO,"show_page");
  page_start=(pde_selected<<22)+(pte_selected<<12);
  this_page=(pgEntry*)a2l((0xFF800000+(page_start>>12)*4));
  sign("this_page entry @%x",this_page);
  sign("=%x",*this_page);
  if (pgIsPresent(*this_page)) {
	page_displayed=1;
	display_content(con,page_start,25);
	nfo_setAction(sc(ENTER),__leave_zoom);
	nfo_setAction(sc(PGUP),__zoom_up);
	nfo_setAction(sc(PGDN),__zoom_down);
  } else {
    print_box(con,30,10,20,3,smallBox);
    kprintc(con,"%CPAGE NOT PRESENT",CON_GOTO(32,11));
  }
  leave();
}

void show_two_pages(console *con,char k)
{
  pgEntry *this_page;
  enter(DBPAGING|DBNFO,"show_page");
  second_page_start=(pde_selected<<22)+(pte_selected<<12);
  this_page=(pgEntry*)a2l(0xFF800000+(second_page_start>>12)*4);
  sign("this_page entry @%x",this_page);
  sign("=%x",*this_page);
  if (pgIsPresent(*this_page)) {
	page_displayed=2;
	display_content(con,page_start,3);
	display_content(con,second_page_start,41);
	nfo_setAction(sc(ENTER),__leave_zoom);
	nfo_setAction(sc(PGUP),__zoom_up);
	nfo_setAction(sc(PGDN),__zoom_down);
  } else {
    print_box(con,30,10,20,3,smallBox);
    kprintc(con,"%CPAGE NOT PRESENT",CON_GOTO(32,11));
  }
  leave();
}


declare_rmi_console_and_char(table_refresh);
declare_rmi_console_and_char(table_move);
declare_rmi_console_and_char(to_map);

//! Displays one pagetable content
void dbPaging_table(console *con)
{
  enter(DBMISC|DBSUB|DBNFO,"db::paging");
  print_box(con,0,2,80,22,bigBox);
  print_hline(con,0,19,80,199,182,196);
  print_vline(con,66,2,17,209,193,179);
  kprintc(con,"%CPageTable",CON_GOTO(67,3));
  table_draw(con);
  nfo_setAction(sc(HOME),__table_refresh);
  nfo_setAction(sc(MVUP),__table_move);
  nfo_setAction(sc(MVDN),__table_move);
  nfo_setAction(sc(MVLF),__table_move);
  nfo_setAction(sc(MVRG),__table_move);
  nfo_setAction(sc(HOME),__to_map);
  if (extraDisplay) extraDisplay(con);
  leave();
}

declare_rmi_console(dbPaging_table);
declare_rmi_console(dbPaging_map);
int pgPannel1;
int pgPannel2;


kStatus remoteCallJob(struct kMsg *job)
{
#ifdef __USE_PROCMAN__
  void (*function)(console*,char) = job->data[0];
  console* con = job->data[1];
  pgSpace *where = job->data[2];

  enter(DBPROC,"remoteCallJob");
  log(KLOG_LOG,0,"remote invocation of %x(%x) into %x");
  pgSwitchSpace(where);
  
  function(con,stored_key);
  leave();
#endif
  return SUCCESS;
}

kStatus dbpgInit()
{
  //  int i;
  enter(DBMISC,"dbpaging::init");
  anykey();
  kprint("Debug Paging Panel Initialized\n");
  sign("registering paging-viewMap\n");
  sign("nfoClient = %x",nfoClient);
  anykey();
  pgPannel1=nfo_register("paging-viewMap",__dbPaging_map);
  kprint("Map-viewer bound to pannel %i",pgPannel1);
  sign("registering paging-viewTable\n");
  anykey();
/*  pgPannel2=nfoRegister("paging-viewTable",__dbPaging_table);
  kprint("Table-viewer bound to pannel %i",pgPannel2);*/
  space=pgCurrSpace();
  anykey();
  //  if (!procRegisterJob) errlog(KLOG_ERROR,KERR_NOENT,"NULL procRegisterJob!");
#ifdef __USE_PROCMAN__
  rmijob=procRegisterJob("remoteCall",remoteCallJob);
  return intleave(rmijob!=0);
#else
  return intleave(SUCCESS);
#endif
}


