/* -- slang -- */
/**************************************************************
 *** Displays some informations about core memory management **
 ***---------------------------------------------------------**
 *** Initial release : by Pype @ october/november 2000       **
 *** Last change : 13-11-01 : pype made a module out of it   **
 ***    Now the microkernel is mature enough and we can assume*
 ***    we won't need to do bug tracking before DEBUG module **
 ***    is loaded :)                                         **
 **************************************************************/



#define __MODULE__


#include <sys/global.h>
#include <sys/showinfo.h>
#include <sys/display.h>
#include <sys/sos.h>
#include <koLib/bitfield.h>
#include <usemod.h>
#include <slang.h>
#include "lostzone.h"

void dbLostZone(console *con);

extern dspBoxPattern *pSmallBox;
extern dspBoxPattern *pBigBox;

#ifndef __DEBUG_MEMMAP__
#define mmObject void
#endif


//! common display part for both LostZone & MemMap

symbols group("ksyms.core")
import ("_MemMap") mmObject* _MemMap;
import ("mmPtr") void** _mmPtr;
import ("lzSystem") lzObject* _lzSystem;
end
import ("ksyms.SOSptr") struct SOSptr *_Sptr;
end

#define lzSystem (*_lzSystem)


#ifdef __DEBUG_MEMMAP__

#define mmPtr (*_mmPtr)

char dbmmTemp[64*16];
dspArea dbmmArea={&dbmmTemp,DA_ASCII,2,4,YELLOW,16,64,1,0};

void dbMemmapCommon(console *con)
{
  enter(DBNFO|DBMISC|DBSUB,"db::memmapCommon");
  printbox(con,0,2,80,22,*pBigBox);
  printhline(con,0,20,80,199,182,196);
  printvline(con,66,2,18,209,193,179);
  printhline(con,66,5,14,195,182,196);
  printhline(con,66,16,14,195,182,196);

  kprintc(con,"%CMemoryMap",CON_GOTO(2,3));
  kprintc(con,"%CMM %x%C%x",CON_GOTO(67,3),mmPtr,
	  CON_GOTO(70,4),MemMap.mapsize);
  sign("according to memmap->base, MM=%x\n",MemMap.base);
  sign("MemMap located @ %x",&MemMap);

  kprintc(con,"%COS %x",CON_GOTO(67,6),code32a);
  kprintc(con,"%CLm %x%C%x",CON_GOTO(67,9),Sptr.lomembase,
	  CON_GOTO(70,10),Sptr.lomemtop-Sptr.lomembase);
  kprintc(con,"%CHm %x%C%x",CON_GOTO(67,12),Sptr.himembase,
	  CON_GOTO(70,13),Sptr.himemtop-Sptr.himembase);

  kprintc(con,"%CMx %x",CON_GOTO(67,15),Sptr.maxhimem);
  leave();
}


//! Show the 4 MB memory Map
void dbMemmapNear(console *con)
{
  int i;
  char code[]={240,250,178,176};
  dword *data=(dword*)((int)mmPtr-(int)code32a);

  enter(DBNFO|DBSUB|DBMISC,"db::MemMapFar");

  dbMemmapCommon(con);
  for (i=0;i<64*16;i++)
    dbmmTemp[i]=code[(setGetBits(data,i*2,2))];
  printarea(con,dbmmArea);

  kprintc(con,"%C%CEach Char is 4Ko,          4 lines to make one MegaOctet",
	 CON_COLOR(LGREY,BLACK),CON_GOTO(4,21));

  leave();
}

//! Show the 64 MB memory Map
void dbMemmapFar(console *con)
{
  int i;
  char code[]={240,250,178,176};
  dword *data=(dword*)((int)mmPtr-(int)code32a);

  enter(DBNFO|DBSUB|DBMISC,"db::MemMapFar");
  dbMemmapCommon(con);
  for (i=0;i<64*16;i++) {
    dword k=data[i];
    if (!(k%0x55555555))
	dbmmTemp[i]=code[k/0x55555555];
    else dbmmTemp[i]='M';
  }
  printarea(con,dbmmArea);

  kprintc(con,"%C%CEach Char is 64Ko,         one whole line is 4 MegaOctets",
	  CON_COLOR(LGREY,BLACK),   CON_GOTO(4,21));

  leave();
}
#endif


//! which "box" is debugged ?
int dblzCurrentBox=0;
//! do we just want a reffresh in LostZone ?
int dblzJustRefresh=0;

static __inline__
void _lostGet(lzZone *zone, int *lo, int *hi,int box)
{
  *lo=(zone)?((int)zone)-box:BOX_SIZE;
  *hi=*lo+((zone)?zone->size:0);
  sign("zone=%x box=%x lo=%x hi=%x\n",zone,box,*lo,*hi);
}


//==========================================================
//! Displays the business state of a box
/*! That box'business is turned into a viewable map from
 *  lost zones list in a DSPAREA
 *///=======================================================
void dbLostZoneBox(console *con,lzZone *list, int box)
{
  int lo,hi,p=0,q=0;
/*  static */
  char temp[64*4]; // buffer for temporary results SHOULD BE STATIC !!
  static dspArea area={NULL,DA_ASCII,1,19,LBLUE,4,64,1,0};

  enter(DBMISC|DBNFO,"dbLostZoneBox");

  memset(temp,178,64*4);

  while (list) {

    sign("making overview from %x\n",list);
    p=0;
    _lostGet(list,&lo,&hi,box);

    while (p<64*4) {
      q=p<<8;
      while (hi<q) {
	list=(list)?(list->next):NULL;
	_lostGet(list,&lo,&hi,box);
      }
      if (q+256<=lo);
      else if (lo<q && q+256<=hi)
	temp[p]=176;
      else temp[p]='M';
      p++;
    }
    list=(list)?list->next:NULL;
  }
  sign("printing overview\n");
  area.data=&temp;
  printarea(con,area);
  leave();
}

void dblzAction(console *con,char k)
{
  enter(DBNFO|DBMISC,"dblz::action");

  dblzJustRefresh=1;
  switch(k) {
  case sc(HOME): dblzCurrentBox=0;
    break;
  case sc(PGUP):
    if (dblzCurrentBox) dblzCurrentBox--;
    break;
  case sc(PGDN):
    if (dblzCurrentBox<lzSystem.first.nbBoxes)
      dblzCurrentBox++;
    break;
  default:
    sign("unrecognized action :(\n");
    break;
  }
  dbLostZone(con);
  leave();
}

void dbLostZone(console *con)
{
  int i,j,n=0;
  lzZone **entries=(lzZone**)((&lzSystem)+1);
  int *biggest=(int*)(entries+lzSystem.first.nbBoxes);

  enter(DBNFO|DBSUB|DBMISC,"dbLostZone");
#ifndef __MODULE__
  sign("LostZn = %x | lzClass = %x",
	&lzSystem,&lzClass);
#else
  sign("LostZn = %x",_lzSystem);
#endif
  sign("!!\n!!\n");
  sign("LostZn @%x -> entries[] @%x biggest[] @%x",
       &lzSystem,entries,biggest);

  anykey();

  if (!dblzJustRefresh) {
    sign("displaying ... ");
    printbox(con,0,2,80,22,*pBigBox);
    printhline(con,0,17,80,204,185,205);
    printvline(con,65,17,6,209,207,179);
    printvline(con,31,2,15,209,207,179);
    printvline(con,61,2,15,203,202,186);

    sign("hlines ... ");
    for (i=5;i<17;i+=3) {
      printhline(con,0,i,62,199,182,196);
      kprintc(con,"%C%c",CON_GOTO(31,i),197);
    }
    nfoSetAction(sc(PGUP),dblzAction);
    nfoSetAction(sc(PGDN),dblzAction);
    nfoSetAction(sc(HOME),dblzAction);
  }
  sign("\n");
  anykey();

  sign("boxes ... ");
  for (i=2;i<62;i+=31)
    for (j=3;j<18;j+=3) {
      lzZone *entry=entries[n];
      if (n==dblzCurrentBox)
	kprintc(con,"%C%CBOX %1x%C",CON_GOTO(i,j),
		CON_COLOR(WHITE,BLACK),n,CON_COLOR(LGREY,BLACK));
      else
	kprintc(con,"%CBOX %1x",CON_GOTO(i,j),n);
      kprintc(con,"    P=%x %x",entry,entry->next);
      kprintc(con,"%C%x S=%x %x",CON_GOTO(i,j+1),biggest[n],entry->size,
	      (entry->next)?entry->next->size:0);
      sign("(%i)",n);
      n++;

    }

  sign("map ... ");
  kprintc(con,"%CMapping Box %i",CON_GOTO(2,18),dblzCurrentBox);
  dbLostZoneBox(con,lzSystem.first.list,
		lzSystem.private[0]+dblzCurrentBox<<16);
  sign("misc ...");
  kprintc(con,"%C%CLostZone",CON_COLOR(WHITE,BLACK),CON_GOTO(62,3));
  kprintc(con,"%C",CON_COLOR(LGREY,BLACK));
  kprintc(con,"%Cseg=%4x",CON_GOTO(64,4),lzSystem.first.selector);
  kprintc(con,"%Cnb =%4x",CON_GOTO(64,5),lzSystem.first.nbBoxes);
  kprintc(con,"%Cbase %x",CON_GOTO(64,7),lzSystem.private[0]);
  kprintc(con,"%Csize %x",CON_GOTO(64,8),lzSystem.first.nbBoxes<<16);
  kprintc(con,"%Cctrl@%x",CON_GOTO(64,10),&lzSystem);
  kprintc(con,"%Cadd()%x",CON_GOTO(64,11),lzSystem.add);
  kprintc(con,"%Cget()%x",CON_GOTO(64,12),lzSystem.get);

  kprintc(con,"%C%c=256 bytes%C%c=free%C%c=used%CM=Mixed",
		CON_GOTO(66,18),219,CON_GOTO(66,19),176,
		CON_GOTO(66,20),178,CON_GOTO(66,21));
  for (i=1;i<65;i+=4)
	kprintc(con,"%C%c",CON_GOTO(i,23),207);
  for (i=1;i<65;i+=16) {
	kprintc(con,"%C%c",CON_GOTO(i,17),209);
	kprintc(con,"%C%c",CON_GOTO(i,23),202);
  }
  sign("ok.\n");
  dblzJustRefresh=0;
  leave();
}

int mmPannel1;
int mmPannel2;
int lzPannel;

kStatus dbMemmapInit(int l)
{
  kStatus ok=FAIL;
  enter(DBMISC,"dbMemmapInit");
#ifdef __DEBUG_MEMMAP__
  mmPannel1=nfoRegister("memmap-zoomin",dbMemmapNear);
  mmPannel2=nfoRegister("memmap-zoomout",dbMemmapFar);
#endif
  lzPannel=nfoRegister("lostzone",dbLostZone);
  leave();
#ifdef __DEBUG_MEMMAP__
  return mmPannel1 && mmPannel2 && lzPannel;
#else
  return lzPannel;
#endif
}
