/* -- slang -- */

/***************************************************************************
 ** DEscriptor table debugger pannel                                      **
 **-----------------------------------------------------------------------**
 ** This pannel allows you to get informations about locals and global    **
 ** descriptor tables and holded descriptors. Arrows make you move around **
 ** one screen. [PGUP] and [PGDN] move the "screen" across the table. The **
 ** [ENTER] key can be used to perform various actions:                   **
 ** - on "link" entries (gates), enter redirect the focus on the target   **
 ** - on "tables" entries (ldt), enter switch to the local table.         **
 ** - on "free" entries, enter follows the free entries list.             **
 ** - on "thread" entries (tss), enter displays the current task state on **
 **    side pannel and activates this thread for debug monitoring: it gets**
 **    access to the debug console for messages displays                  **
 **-----------------------------------------------------------------------**
 ** Initial release : pype - a long time ago.                             **
 ** LAst changes : no more dependent on PAGER2.                           **
 ** pype@1.7.3 : replaced ASCII codes by \xA5 \xC1 \x1 :)                 **
 ** last debug : pype@1.7.3 : load GDT before using it :)                 **
 ***************************************************************************/

#include <api/kernel.api>
#include <sys/global.h>

#define __SYS__SHOWINFO_BASIC_PREFIX(x) nfo##x
#define __DISPLAY_BOX_PREFIX(x) print##x
#include <api/display.api>
#include <x86/descrtbl.h>
#include <slang.h>
#include "noexport.h"

ia32TblReg gdtr;
ia32TblReg idtr;
ia32_descriptor *idt;
ia32_descriptor *gdt;
ia32_descriptor *table;
word ldt;
word entry_selected;
word entry_viewed;
byte firsttime=1;
word tss=0;
//extern int *DbPid;
//extern struct pgSpace *space;

dspBoxPattern gridBoxes[]={
  /* center */ {196,196,179,179, 197,197,197,197},
  /* down   */ {196,205,179,179, 197,197,207,207},
  /* up     */ {205,196,179,179, 209,209,197,197},
  /* banner */ {205,205,179,179, 209,209,207,207},

  /* right  */ {196,196,179,186, 197,182,197,182},
  /* downrg */ {196,205,179,186, 197,182,207,188},
  /* upright*/ {205,196,179,186, 209,187,197,182},
  /* rgban  */ {205,205,179,186, 209,187,207,188},

  /* left   */ {196,196,186,179, 199,197,199,197},
  /* downlf */ {196,205,186,179, 199,197,200,207},
  /* upleft */ {205,196,186,179, 201,209,199,197},
  /* lfban  */ {205,205,186,179, 201,209,200,207},
};

char * regs_name[]={"eax","ecx","edx","ebx","esp","ebp","esi","edi"};

#define GRID_UP 0
#define GRID_DN 4
#define GRID_LF 0
#define GRID_RG 3

#define grid_dn(i,j) (j==GRID_DN)
#define grid_up(i,j) (j==GRID_UP)
#define grid_lf(i,j) (i==GRID_LF)
#define grid_rg(i,j) (i==GRID_RG)

static int grid(i,j) 
{
  return (grid_dn(i,j)+grid_up(i,j)*2+grid_rg(i,j)*4+grid_lf(i,j)*8);
}
//! symbolic names for descriptors types (see your IA-32 manual)
char *sysDescrType[]={
  "-- free --",
  "- unused -",
  "-- LDT  --",
  "- unused -",
  "- unused -",
  "TaskGate .",
  "- unused -",
  "- unused -",
  "-- lock --",
  "avl. TSS32",
  "-reserved-",
  "busy TSS32",
  "CallGate .",
  "-reserved-",
  "IntGate  .",
  "TrapGate .",
};
 

void dbTblOne(console *con, ia32_descriptor *view,int x,int y)
{
  struct ia32_segDescriptor *seg=&(view->seg);
  if (iaSeg_isCode(view)) {
    kprintc(con,"%CCODE%s %c%c%c%c%1i%c %1i",CON_GOTO(x+1,y+1),
	    (seg->flags & IAFLAG_BIG)?"32":"16",
	    (seg->type & IACODE_CONFORMING)?'C':'-',
	    (seg->type & IACODE_READABLE)?'R':'-',
	    (seg->type & IACODE_ACCESSED)?'A':'-',
	    (seg->present)?'P':'-',
	    seg->dpl,
	    (seg->flags & IAFLAG_GRAN4K)?'G':'-',
	    seg->flags & IAFLAG_AVL
	    );
    kprintc(con,"%Cbase = %x",CON_GOTO(x+1,y+2),iaSeg_base(view));
    kprintc(con,"%Csize = %x",CON_GOTO(x+1,y+3),iaSeg_limit(view));
  }
  else if (iaSeg_isData(view)) {
     kprintc(con,"%CDATA%s %c%c%c%c%1i%c %1i",CON_GOTO(x+1,y+1),
	    (seg->flags & IAFLAG_BIG)?"32":"16",
	    (seg->type & IADATA_EXPDOWN)?'E':'-',
	    (seg->type & IADATA_RW)?'W':'-',
	    (seg->type & IADATA_ACCESSED)?'A':'-',
	    (seg->present)?'P':'-',
	    seg->dpl,
	    (seg->flags & IAFLAG_GRAN4K)?'G':'-',
	    seg->flags & IAFLAG_AVL
	    );
    kprintc(con,"%Cbase = %x",CON_GOTO(x+1,y+2),iaSeg_base(view));
    kprintc(con,"%Csize = %x",CON_GOTO(x+1,y+3),iaSeg_limit(view));
  }
  else {
    kprintc(con,"%Csys: %s",CON_GOTO(x+1,y+1),sysDescrType[view->any.type]);
    switch(view->any.type) {
    case IATYPE_LDT:
    case IATYPE_TSS:
    case IATYPE_BUSYTSS:
      kprintc(con,"%Cbase = %x",CON_GOTO(x+1,y+2),iaSeg_base(view));
      kprintc(con,"%Csize = %x",CON_GOTO(x+1,y+3),iaSeg_limit(view));
      break;
    case IATYPE_CALLGATE:
    case IATYPE_TRAPGATE:
    case IATYPE_INTGATE:
    case IATYPE_TASKGATE:
      kprintc(con,"%C%1x",CON_GOTO(x+15,y+1),view->gate.dpl);
      kprintc(con,"%Csel. =     %4x",CON_GOTO(x+1,y+2),iaSeg_selector(view));
      kprintc(con,"%Coff. = %x",CON_GOTO(x+1,y+3),iaSeg_offset(view));
      break;
    case IATYPE_FREE:
      kprintc(con,"%Cnext =     %4x",CON_GOTO(x+1,y+3),view->free.next);
      break;
    default:
      break;
    }
  }
}

void dbTblMain(console *con,ia32_descriptor *view, int from)
{
  int i,j;
  int size;
#define x(i) (i*16)
#define y(j) (j*4+2)
  enter(DBNFO|DBMISC,"dbtable::main");

  size=(ldt!=0xffff)?table[0].free.size*8:idtr.limit;

  for (j=GRID_UP;j<=GRID_DN;j++)
    for (i=GRID_LF;i<=GRID_RG;i++) {
      print_box(con,x(i),y(j),17,5,gridBoxes[grid(i,j)]);
      if (from==entry_selected) kprintc(con,"%C",CON_COLOR(YELLOW,BLACK));
      if (from<size)
	dbTblOne(con,view++,x(i),y(j));
      if (from==entry_selected) {
	if (ldt==0xffff) {
	  int intno=from/8;
	  char *msg=(intno<0x20)?"EXC":
			((intno<0x30)?"IRQ":"INT");
	  intno=(intno>=0x20 && intno <0x30)?intno-0x20:intno;
	kprintc(con,"%C%C %s %2x %C",CON_COLOR(WHITE,BLACK),
		CON_GOTO(x(i)+2,y(j)),msg,intno,CON_COLOR(LGREY,BLACK));
	}
	else{
	kprintc(con,"%C%C %4x %C",CON_COLOR(WHITE,BLACK),
		CON_GOTO(x(i)+3,y(j)),from,CON_COLOR(LGREY,BLACK));
	}
      }
      from+=8;
    }
  leave();
}

void dbTssSide(console *con)
{
  ia32Tss *t;
  dword* regs;
  int i;
  enter(DBNFO|DBMISC,"dbtable::tss");
  kprintc(con,"%C\xc4[TSS%4x]\xc4",CON_GOTO(66,3),ldt);
  t=(ia32Tss*)a2l(segGetBase(tss));
  regs=&(t->regs.eax);
  for (i=0;i<8;i++) 
    kprintc(con,"%C%s %x",CON_GOTO(66,4+i),regs_name[i],regs[i]);
  kprintc(con,"%Ceip %x",CON_GOTO(66,12),t->eip);
  print_hline(con,65,13,15,196,180,196);
  kprintc(con,"%Ccr3 %x",CON_GOTO(66,14),t->cr3);
  kprintc(con,"%Cldt     %4x",CON_GOTO(66,15),t->ldt.raw);
  kprintc(con,"%Css0     %4x",CON_GOTO(66,16),t->ss0.raw);
  kprintc(con,"%Csp0 %x",CON_GOTO(66,17),t->esp0);
  print_hline(con,65,18,15,196,180,196);
  kprintc(con,"%Cc:%4x e:%4x",CON_GOTO(66,19),t->cs.raw,t->es.raw);
  kprintc(con,"%Cd:%4x f:%4x",CON_GOTO(66,20),t->ds.raw,t->fs.raw);
  kprintc(con,"%Cs:%4x g:%4x",CON_GOTO(66,21),t->ss.raw,t->gs.raw);
  leave();
}

void dbTblSide(console *con)
{
  word ldt_copy=0;
  int i;
  enter(DBNFO|DBMISC,"dbtable::side");
  for (i=4;i<22;i++)
    kprintc(con,"%C              \xb3",CON_GOTO(65,i));
  if (tss) {
    dbTssSide(con);
    return;
  }
  asm volatile("sgdt %0"::"m"(gdtr));
  kprintc(con,"%CGDTR:",CON_GOTO(66,4));
  kprintc(con,"%Climit = %4x",CON_GOTO(66,5),gdtr.limit);
  kprintc(con,"%Cbase %x",CON_GOTO(66,6),gdtr.base);
  kprintc(con,"%Cref %x",CON_GOTO(66,12),a2l(0));
  gdt=(ia32_descriptor*)a2l(gdtr.base);
  asm volatile("sldt %0"::"m"(ldt_copy));
  kprintc(con,"%Cldtr = %4x",CON_GOTO(66,7),ldt_copy);
  if (table==gdt)
    kprintc(con,"%C\xc4\xc4\xc4[GDT]\xc4\xc4\xc4",CON_GOTO(66,3));
  else if (table==idt)
    kprintc(con,"%C\xc4\xc4\xc4[IDT]\xc4\xc4\xc4",CON_GOTO(66,3),ldt);
  else
      kprintc(con,"%C\xc4[LDT%4x]\xc4",CON_GOTO(66,3),ldt);

  kprintc(con,"%Csize = %4x",CON_GOTO(66,10),table[0].free.size);

  kprintc(con,"%Craw %x%Craw %x",
	CON_GOTO(66,11),table[entry_selected>>3].raw[0],
	CON_GOTO(66,12),table[entry_selected>>3].raw[1]);
  kprintc(con,"%Csel=%x",CON_GOTO(66,13),table+(entry_selected>>3));
  leave();
}

void _draw(console *con)
{
  dbTblSide(con);
  dbTblMain(con,table+(entry_viewed>>3),entry_viewed);
}

void _refresh(console *con, char k)
{
  entry_selected=0;
  entry_viewed=0;
  table=gdt;
  ldt=0;
  tss=0;
  _draw(con);
}

void _interrupts(console *con, char k)
{
  entry_selected=0;
  entry_viewed=0;
  table=idt;
  ldt=0xffff;
  tss=0;
  _draw(con);
}

void _move(console *con,char k)
{
  switch(k) {
  case sc(MVUP):
    entry_selected-=32;break;
  case sc(MVDN):
    entry_selected+=32;break;
  case sc(MVLF):
    entry_selected-=8;break;
  case sc(MVRG):
    entry_selected+=8;break;
  }
  entry_selected=entry_viewed+(((entry_selected>>3)%20)<<3);
  dbTblMain(con,table+(entry_viewed>>3),entry_viewed);
}

void _fastmove(console *con,char k)
{
  word oldviewed=entry_viewed;
  int size=(ldt!=0xffff)?table[0].free.size*8:idtr.limit;

  if (k==sc(PGUP)) entry_viewed-=160;
  else entry_viewed+=160;
  if (entry_viewed>size)
    entry_viewed=oldviewed;
  _draw(con);
}

void _goto(console *con,char k)
{
  ia32_descriptor *d=table+(entry_selected>>3);
  word target;

  switch(d->any.type) {
  case IATYPE_FREE:
    target=(d->free.next)*8+(entry_selected & IA_TIMASK);
    break;
  case IATYPE_CALLGATE:
  case IATYPE_TASKGATE:
    target=iaSeg_selector(d);break;
  case IATYPE_LDT: {
    vaddr_t base=iaSeg_base(d);
    table=(ia32_descriptor*) a2l(base);
    ldt=entry_selected;
    entry_selected=0x04;
    entry_viewed=0x04;
    _draw(con);
    return;
  }
  case IATYPE_TSS:
  case IATYPE_BUSYTSS:
  {
    vaddr_t tss_base;
    struct ia32Tss *tss_struct;
    int i;

    tss=entry_selected;
    DbPid=entry_selected;
    for (i=0;i<DEBUGMAXDEPTH;i++) {
      DbStk[i]=DBINIT;
      DbNam[i]="lost in switch";
    }
    skiplevel=0;
    log(KLOG_LOG,0,"selected TSS %4x for debug display",entry_selected);
    /* recovers the CR3 field of the designated TSS then search the
       corresponding address space descriptor from the database.
       Once found, change "space" variable to this value
    */
    tss_base=segGetBase(entry_selected);
    tss_struct=(struct ia32Tss*)a2l(tss_base);

    _draw(con);
    return;
  }
  default:
    return;
  }
  if (!(target & IA_TIMASK)) {
    table=gdt;
  }
  entry_selected=target&(~3);
  if (target/160 != entry_viewed/160)
	  entry_viewed=target&(~3);
  entry_viewed=(entry_viewed & ~IA_TIMASK)|(entry_selected & IA_TIMASK);
  _draw(con);
}


//! Affiche le contenu de la table s,Ai(Blectionn,Ai(Be.
void dbTbl(console *con)
{
  enter(DBMISC|DBNFO,"dbTbl::display");
  kprintc(con,"%C",CON_CLEAR);
  print_box(con,0,3,80,20,smallBox);
  if (firsttime) {
    _refresh(con,0);
    _refresh(con,0);
    firsttime=0;
  } else _draw(con);
  nfo_setAction(sc(HOME),_refresh);
  nfo_setAction(sc(MVUP),_move);
  nfo_setAction(sc(MVDN),_move);
  nfo_setAction(sc(MVLF),_move);
  nfo_setAction(sc(MVRG),_move);
  nfo_setAction(sc(PGUP),_fastmove);
  nfo_setAction(sc(PGDN),_fastmove);
  nfo_setAction(sc(ENTER),_goto);
  nfo_setAction(sc(END),_interrupts);
  leave();
}

int tblPannel;

kStatus dbtblInit() 
{
  //  int i;
  
  gdt=(ia32_descriptor*)a2l(gdtr.base);
  table=gdt;

  enter(DBMISC,"dbtable::init");
  log(KLOG_LOG,0,"Performing size-check...");
  if (sizeof(ia32_descriptor)!=8) {
  kprint("Size Report:\n"
	"ia32_descriptor   : %i bytes\n"
	"ia32_segDescriptor: %i bytes\n"
	"ia32_gateDescriptor:%i bytes\n",
	sizeof(ia32_descriptor),sizeof(struct ia32_segDescriptor),
	sizeof(struct ia32_gateDescriptor));
   sign("Invalid ia32_descriptor size: %i",
	  sizeof(ia32_descriptor));
   error("invalid internal structure size");
  }
  anykey();

  asm("sidt %0"::"m"(idtr));
  idt=(ia32_descriptor*) a2l(idtr.base);

  kprint("Debug Table Panel Initialized\n");
  sign("registering paging-viewMap\n");
  sign("nfoClient = %x",nfoClient);
  anykey();
  tblPannel=nfo_register("descriptorTables",dbTbl);
  anykey();
  return intleave(gdt!=NULL);
}

