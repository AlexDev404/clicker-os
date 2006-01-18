/************************************************************************
 ** selector.c                                                         **
 **--------------------------------------------------------------------**
 ** IA32 descriptor tables management                                  **
 ** The first entry of each table (GDT or LDT) is reserved to store    **
 ** free descriptors informations                  .                   **
 **--------------------------------------------------------------------**
 ** Initial Release : pype  - september 2000 (core/mem/einstein.c)     **
 ** Last Change : pype - 15.3.1 : lock, unlock, select, free...        **
 **                  added createLdt in this file                      **
 **  pype - 06.05.01 : multithread support.                            **
 ** Last Debug : pype - 23.3.2 : bad operators priority in _segGet     **
 ** pype - 13.1.4 : prevent you from freeing core system segments.     **
 ** pype@01.07.03 : thou shalt not follow the NULL pointer             **
 **     (because chaos and madness awaits thee at its end)             **
 ************************************************************************/
//#define __NO_DEBUG__
@plugin "symbols.pl"

#include <sys/global.h>
#ifndef __IA32__
#error "this file cannot be used with this architecture"
#endif


#include <x86/descrtbl.h>
#include <sys/args.h>
#include <sys/mutex.h>
#include <sys/kalloc.h>
#include "noexport.h"

//! logical pointer to the GDT.
ia32_descriptor *gdt=NULL;

extern ia32TblReg gdtr;

//! mask for keeping "Requested privilege level" field of a selector
#define IA_RPLMASK 0x0003
//! mask for extracting "table indicator" bit of a selector
#define IA_TIMASK  0x0004
//! mask for keeping "index" field of a selector
#define IA_SELECTORMASK 0xFFF8


//! if set, allocate all LDT in kernel memory.
#define __DEBUG_LDT__

#define KERNEL_LDT_ENTRIES 256

#ifdef GENERAL_PROTECTION_FAILURE
#include <sys/interrpt.h>
#include <sys/sos.h>
//! Handler descriptor for segmentation faults.
irqHandler gpfHandler={pname:"default GPF"};


//! Segmentation faults handler.
int irqGpfHandler (int no, void *data)
{
  excCpuState *cpu=(excCpuState*)no;
  log(KLOG_PANIC,0,"General Protection Failure (%x)",cpu->errcode);

  enter(DBMAIN,"GPF Handler");
  sign("caught %2x",no);

  irqDumpState(cpu);
  logBackTrace(cpu->ebp);
  fatal("GPF");

  return intleave(FAIL);
}
#endif

//-------------------------------------------------------------------
//! Descriptor management initialisation
/*! We mainly have to build an empty list for descriptors and set 
 *  the table size in descriptor 0
 *  We also build the kernel-process LDT.
 *///----------------------------------------------------------------
/**** modinit_h ****/
kStatus descrTblInit()
{
  word last=0;
  word ldt;
  int free,i;
  enter(DBINIT,"descriptorTables::init");
  asm volatile("sgdt %0"::"m"(gdtr));
  gdt=(ia32_descriptor*)a2l(gdtr.base);
  sign("gdtr @ %x | gdtr.size = %x \n",&gdtr,gdtr.limit);
  sign("gdtr.base = %x | code32a = %x | gdt = %x\n",gdtr.base,code32a,gdt);
  anykey();

  if (sizeof(ia32_descriptor)>8) fatal("Bad descriptor size!");

  segTblInit(gdt,(gdtr.limit+1)>>3);
#ifdef GENERAL_PROTECTION_FAILURE
  sign("installing GPF handler\n");
  irqSetHandler(exc(GENERAL_PROTECTION_FAILURE),&gpfHandler,
		irqGpfHandler,NULL,
		IRQ_ACTIVE|IRQ_MAYBLOCK|IRQ_EXCEPTION,7);
  log(KLOG_LOG,0,"GPF handler installed");
#endif

#ifndef __FOLLOW_NULL_POINTER__
  {
    short i=gdt[0].free.next;
    
    sign("activating microkernel NULL pointer protection\n");
    kprint(" microkernel protection against NULL pointer : activated\n");
#ifdef __NO_SEPARATE_STACK_SEGMENT    
    gdt[0].free.next=gdt[i].free.next;
    gdt[i]=gdt[2];
#endif
  /****
   * protects kernel from using null pointers by making DS being a 
   * segment that only allows [0x00001000 .. 0xffffffff].
   * This is implemented by an expand-down big segment with limit=1.
   * Because we need unmoved sysglocals, we want SS.limit to remain
   * the same, so we copy the previous descriptor in a new place and
   * reload SS aswell.
   ***/
    gdt[2].seg.type|=IADATA_EXPDOWN;
    gdt[2].seg.limit_lo=1;
    gdt[2].seg.limit_hi=0;
    
    asm volatile("mov %ds, %ax; mov %ax, %ds");
#ifdef __NO_SEPARATE_STACK_SEGMENT
    asm volatile("mov %0, %%ss"::"g"(i*8));
#endif
    anykey();
  }
#endif
  sign("creating a LDT.\n");
  if (ldt=createLdt(KERNEL_LDT_ENTRIES)) {
    setCurrTable(ldt);
    return intleave(SUCCESS);
  }

  errlog(KLOG_SEVERE,0,"Cannot create system LDT :(");
}





/**** modinit ****
 {"Descriptors Tables",INIT_STAGE2|INIT_USES,descrTblInit},
*****************/



//=================================================================
//! GEt the address of a descriptor which selector is given
/*! the TI bit of the selector tells if it relates to GDT or to LDT
  If set, ldt will be the LDT selector to be used (0 means current
  LDT out of LDTR register)
*///=================================================================
ia32_descriptor *_segGet(word sel, word ldt)
{
  vaddr_t base=0;
  int limit;

  enter(DBMEM|DBALLOC,"segment::getDescriptor");
  sign("looking for descriptor %4x",sel);

  if (sel & IA_TIMASK) {
    ia32_descriptor *ldtDesc;
    ldt=(ldt)?ldt:currtable();
    if (!ldt) {
      log(KLOG_ERROR,KERR_PARAM,"attempt to use a NULL ldt");
      return xleave(NULL);
    }
    sign("looking for ldt %x...",ldt);
    if (!(ldtDesc=_segGet(ldt & ~IA_TIMASK,0))) 
      return xleave(NULL);
    if (ldtDesc->any.type!=IATYPE_LDT) {
      log(KLOG_ERROR,KERR_PARAM,
	     "invalid descriptor type %x2 for a LDT.",ldtDesc->any.type);
      return xleave(NULL);
    }
    sign("ok\n");
    limit=iaSeg_limit(ldtDesc); // ! tables can't be bigger than 64K
    base=iaSeg_base(ldtDesc);
  }
  else {
    base=gdtr.base;
    limit=gdtr.limit;
    sign("in gdtr @ %x\n",base);
  }
  if ((sel & IA_SELECTORMASK) > limit) {
    log(KLOG_WARNING,KERR_PARAM,
	"_segGet: selector %4x out of limits (%i bytes in %4x)",sel,limit,ldt);
    return xleave(NULL);
  }
  sign("everything okay, returning %x from table @%x",sel,base);
  leave();
  return (ia32_descriptor*)(a2l(base)+(sel & IA_SELECTORMASK));
}


//--------------------------------------------------------------------
//! Finds the descriptor table associated to a selector
/*! - Selector 0 stands for GDT itself
 *  - the returned address doesn't guarantees we're in the right
 *    address space! accessing to a table from another address space
 *    may have unforseen consequences
 *  - a LOGICAL address is returned
 *///------------------------------------------------------------------
static ia32_descriptor *_segTable(word ldt)
{
  ia32_descriptor *table=NULL;
  enter(DBMEM|DBALLOC|DBMISC,"seg::getTable");
  if (ldt) {
    sign("searching ldt %x",ldt);
    kSysLock(&(gdt[0].free.lock));
    table=_segGet(ldt & ~IA_TIMASK,0);
    if (!table || table->any.type!=IATYPE_LDT) {
      log(KLOG_ERROR,KERR_PARAM,"not a valid LDT %x",ldt);
    } else table=(ia32_descriptor*)a2l(iaSeg_base(table));
    kSysUnlock(&(gdt[0].free.lock));
  } else table=gdt;
  sign("table found @ %x\n",table);
  leave();
  return table;
}


/*! \addtogroup archsegments microkernel.arch.i386.segments
 *  provides an interfaces to i386 segmentation unit.
 *  \see kds://ksyms.seg.*
 *  @{
 */
group "ksyms.seg" {

     
word export("ldt") createLdt(int nbentries)
{
  void *mem;
  word selector;
  enter(DBMEM|DBALLOC,"memtest::createLdt");
  sign("kallocating memory (%x bytes)\n",nbentries*8);
#ifdef __DEBUG_LDT__
  mem=kalloc(KMEM_KERNEL,nbentries*8);
#else
  mem=kalloc(KMEM_USER,nbentries*8);
#endif
  sign("selecting selector...");
  if (selector=segSelect(0)) {
    sign(" got %x",selector);
    sign("creating GDT entry\n");
    anykey();
    segSetLdt(0,selector,l2a(mem),nbentries,NULL);
    sign("activating\n");
    anykey();
    memset(mem,0,nbentries*8);
    segTblInit((ia32_descriptor*)mem,nbentries);
    segUnlock(0,selector);
    sign("done\n");
  }
  anykey();
  leave();
  return selector;
}



void export("init") segTblInit(ia32_descriptor *tbl,int nbentries)
{
  word last=0;
  int free,i;

  enter(DBMEM|DBALLOC,"seg::tblInit");
  tbl[0].free.size=nbentries;
  sign("reverse-looking for free entries");
  for (i=tbl[0].free.size-1;i>=0;i--) {
    if (iaSeg_isFree(tbl+i)) {
      sign("x");
      tbl[i].free.next=last;
      last=i;
      free++;
    } else sign(".");
  }
  sign(" %i free entries found\n",free);
  leave();
}


     //=================================================================
     //! returns the type of the selector-given segment
     //=================================================================
int export("getType") segGetType(word sel)
{
  ia32_descriptor *d=NULL;
  enter(DBMEM|DBALLOC,"segment::gettype");

  d=_segGet(sel,0);
  return intleave(d?d->any.type:0);
}


     //=================================================================
     //! returns the base address of the selector-given segment
     //=================================================================
vaddr_t export("getBase") segGetBase(word sel)
{
  ia32_descriptor *d=NULL;
  vaddr_t p;
  enter(DBMEM/*|DBALLOC*/,"segment::getbase");
  sign("selector = %x",sel);
  d=_segGet(sel,0);
  if (!d) return intleave(INV_VADDR);
  p=iaSeg_base(d);
  sign("base = %x",p);
  return intleave(p);
}


     //=================================================================
     //! returns the size of the selector-given segment
     /*! If the selector is EXPAND-DOWN mode, the return value is
      *  negative
      *///==============================================================
int export("getSize") segGetSize(word sel)
{
  ia32_descriptor *d;
  int l;
  enter(DBMEM|DBALLOC,"segment::getlimit");

  d=_segGet(sel,0);
  if (!d) return intleave(0);
  l=iaSeg_limit(d);
  sign("value = %x (granularity = %s)\n",l,
       (d->seg.flags & IAFLAG_GRAN4K)?"4 Ko":"1 byte");
  if (l && (d->seg.type &
	    (IATYPE_CLASSMASK|IADATA_EXPDOWN)==(IATYPE_DATA|IADATA_EXPDOWN))){
    sign("expand-down segment\n");
    l=-l;
  }
  return intleave(l);
}


     //--------------------------------------------------------------------
     //! allocates a selector in a table
     /*! returns the reserved entry or 0 if no more entry is available.
      *  The allocated entry is locked in invalid type 8
      * \error : KERR_NOMEM if no more selector is available
      *///-----------------------------------------------------------------
word export("select") segSelect(word ldt)
{
  ia32_descriptor *table;
  word i=0;
  enter(DBMEM|DBALLOC,"seg::select");
  if (table=_segTable(ldt)) {
    kSysLock(&(table[0].free.lock));
    if (i=table[0].free.next) {
	sign("allocating entry #%i...\n",i);
	table[0].free.next=table[i].free.next;
	table[i].any.type=IATYPE_RESERVED;
	sign("done\n");
	i=(i<<3)|(ldt?IA_TIMASK:0);
	sign("returned selector is %x",i);
    } else seterrno(KERR_NOMEM);
    kSysUnlock(&(table[0].free.lock));
  } else seterrno(KERR_NOMEM);
  return intleave(i);
}


     //-----------------------------------------------------
     //! frees a selector
     /*! trying to free a free selector is an error.
      *  We also check the table exist and that the selector
      *  number is within its bounds.
      *///--------------------------------------------------
kStatus export("free") segFree(word ldt, word sel)
{
  ia32_descriptor *table;
  kStatus ok=FAIL;
  word idx=sel>>3;
  enter(DBMEM|DBALLOC,"seg::free");
  if (!ldt && sel<0x30) 
    errlog(KLOG_ERROR,KERR_PARAM,
	   "cowardly refusing to free selector %4x from %4x",sel,ldt);

  sign("retrieving table...");
  if ((table=_segTable(ldt)) && idx < table[0].free.size) {
    sign("%x \n testing type...",table);
    kSysLock(&(table[0].free.lock));
    if (table[idx].any.type!=IATYPE_FREE) {
      sign("ok\n");
      table[idx].any.type=IATYPE_FREE;
      table[idx].any.present=0;
      table[idx].free.next=table[0].free.next;
      table[0].free.next=idx;
      sign("entry %x freed\n",idx);
      ok=SUCCESS;
    }
    kSysUnlock(&(table[0].free.lock));

  }
  return intleave(ok);
}


//! locks an descriptor table entry (reset PRESENT bit to 0)
kStatus export("lock") segLock(word ldt, word sel)
{
  ia32_descriptor *table;
  kStatus ok=FAIL;
  word idx=sel>>3;
  enter(DBMEM|DBALLOC,"seg::lock");
  sign("retrieving table...");
  if ((table=_segTable(ldt)) && idx < table[0].free.size) {
    sign("%x \n testing type...",table);
    kSysLock(&(table[0].free.lock));
    if (table[idx].any.type!=IATYPE_FREE) {
      sign("ok\n");
      table[idx].any.present=0;
    }
    kSysUnlock(&(table[0].free.lock));
  }
  return intleave(ok);
}


//! unlocks a descriptor table entry (set PRESENT bit to 1)
kStatus export("unlock") segUnlock(word ldt, word sel)
{
  ia32_descriptor *table;
  kStatus ok=FAIL;
  word idx=sel>>3;
  enter(DBMEM|DBALLOC,"seg::unlock");
  sign("retrieving table...");
  if ((table=_segTable(ldt)) && idx < table[0].free.size) {
    sign("%x \n testing type...(%x)",table,table[idx].any.type);
    kSysLock(&(table[0].free.lock));
    if (table[idx].any.type!=IATYPE_FREE && 
	table[idx].any.type!=IATYPE_RESERVED ) {
      sign("ok\n");
      table[idx].any.present=1;
    } else log(KLOG_ERROR,0,"unlocking an invalid entry %4x in table %4x",
	       sel,ldt);
    kSysUnlock(&(table[0].free.lock));
  }
  return intleave(ok);
}


     //----------------------------------------------------------------------
     //! Changes parameters for a descriptor table entry.
     /*! WARNING!  : the given type will change the interpretation of 
      *              remaining parameters. Please use segSetXYZ macros
      * \param sel : descriptor number to be modifed (not the selector!)
      *///-------------------------------------------------------------------
kStatus export("set") segSet(word ldt, word sel, enum ia32_descrtype type,...)
{
#undef throw
#define throw(x,y,z...) {log(x,y,##z); goto catch;}

  ia32_descriptor *table;
  kStatus ok=FAIL;
  va_list args;
  word idx=sel>>3;

  enter(DBMEM|DBALLOC,"seg::set");

  if (!ldt && sel<0x20) 
    errlog(KLOG_ERROR,KERR_PARAM,
	   "cowardly refusing to set selector %4x from %4x",sel,ldt);

  sign("retrieving table...");

  if ((table=_segTable(ldt)) && idx < table[0].free.size) {
    sign("%x \n testing type... (%x)",table,table[idx].any.type);
    kSysLock(&(table[0].free.lock));

    if (table[idx].any.type!=IATYPE_FREE) {
      sign("ok\n");
      va_start(args,type);
      switch(type) {
      case IATYPE_LDT: {
	vaddr_t base=va_arg(args,dword);
	vaddr_t limit=va_arg(args,dword);
	//	pgSpace *extra=(pgSpace*)va_arg(args,pgSpace*);
	sign("making a LDT entry");
	if (ldt) throw(KLOG_ERROR,KERR_GDTREQ,
			"attempt to create a LDT in another LDT!");
	if (limit<0xffff) {
	  table[idx].seg=(struct ia32_segDescriptor) {
		type:IATYPE_LDT,
		base_lo:base & 0xffff,
		base_me:(base & 0xff0000)>>16,
		base_hi:base>>24,
		limit_lo:limit,
		limit_hi:0,
		flags:0,
	  };
	} else throw(KLOG_ERROR,KERR_PARAM,"invalid LDT limit");
	ok=SUCCESS;
	break;
      }
      case IATYPE_TSS: {
	dword base=va_arg(args,dword);
	dword size=va_arg(args,dword);
	int flags=va_arg(args,int);
	dword limit;
	sign("making a TSS entry\n");
	if (ldt) throw(KLOG_ERROR,KERR_GDTREQ,
			"attempt to create a TSS in a LDT!");
	if (size<104) throw(KLOG_ERROR,KERR_PARAM,"invalid segment size");
	limit=(flags & IAFLAG_GRAN4K)?(size-1)>>12:(size-1);
	table[idx].seg=(struct ia32_segDescriptor){
	  limit_lo:limit & 0xffff,
	  base_lo:base & 0xffff,
	  base_me:(base & 0xff0000)>>16,
	  type:IATYPE_TSS,
	  limit_hi:limit >> 16,
	  flags:flags, base_hi:base >> 24
	};
	ok=SUCCESS;
	break;
      }
      case IATYPE_CODE:

      case IATYPE_DATA: {
	dword base=va_arg(args,dword);
	dword size=va_arg(args,dword);
	int typ=va_arg(args,int);
	int flags=va_arg(args,int);
	dword limit;

	sign("making a regular-segment entry\n");
	limit=(flags & IAFLAG_GRAN4K)?((size-1)>>12):(size-1);

	sign("limit = %x",limit);
	table[idx].seg=(struct ia32_segDescriptor){
	  limit_lo:limit & 0xffff,
	  base_lo:base & 0xffff,
	  base_me:(base & 0xff0000)>>16,
	  type:typ & 0x1f,
	  dpl:(typ & IATYPE_DPLMASK)/IATYPE_DPL1,
	  present:0,
	  limit_hi:limit >> 16,
	  flags:flags,
	  base_hi:base >> 24
	};
	ok=SUCCESS;
	break;
      }
      case IATYPE_TASKGATE: {
	word target=va_arg(args,word);
	int dpl=va_arg(args,int);

	sign("making task-gate...");
	if (!iaSeg_isTask(gdt+(target>>3)))
	  throw(KLOG_ERROR,KERR_PARAM,"target for taskgate is not a task!");
	table[idx].gate=(struct ia32_gateDescriptor){
	  selector:target,
	  type:IATYPE_TASKGATE,
	  dpl:dpl & 3
	};
	sign("raw = %x %x\n",table[idx].raw[0],table[idx].raw[1]);
	ok=SUCCESS;
	break;
      }
      case IATYPE_CALLGATE: {
	word target=va_arg(args,word);
	dword offset=va_arg(args,dword);
	int dpl=va_arg(args,int);
	sign("making a callgate...");
	table[idx].gate=(struct ia32_gateDescriptor){
	  offset_lo:offset & 0xffff,
	  selector:target,
	  type:IATYPE_CALLGATE,
	  dpl:dpl & 3,
	  offset_hi:offset>>16
	};
	sign("raw = %x %x\n",table[idx].raw[0],table[idx].raw[1]);
	ok=SUCCESS;
	break;
      }
      }
    }
    catch:
    kSysUnlock(&(table[0].free.lock));
  }
  return intleave(ok);
}
/* @} */

}
