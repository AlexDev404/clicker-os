/******************************************************************
 ** Structure of segments descriptors tables                     **
 **--------------------------------------------------------------**
 ** All segments descriptors are Intel IA32 architecture specifics*
 ** every component that use them will therefore also become     **
 ** platform-specific                                            **
 **--------------------------------------------------------------**
 ** Initial release: Pype 14.03.01 - need tables for TSS building**
 ******************************************************************/

#ifndef __X86_DESCRTBL_H
#define __X86_DESCRTBL_H

#ifndef __IA32__
#error "not supported under this architecture"
#endif

#include <sys/thread.h>
//#include <mem/paging.h>
#define PACKED __attribute__((packed))

#define GENERAL_PROTECTION_FAILURE CPU_GENERAL_PROTECTION
//#define STACK_FAULT CPU
#define USS 0x10

#define KERNEL_CODE_SEG 0x08
#define KERNEL_DATA_SEG 0x10

//! mask for keeping "Requested privilege level" field of a selector
#define IA_RPLMASK 0x0003
//! mask for extracting "table indicator" bit of a selector
#define IA_TIMASK  0x0004
//! mask for keeping "index" field of a selector
#define IA_SELECTORMASK 0xFFF8

//! structure of a (Global/Interrupt) table register cache.
typedef struct ia32TblReg {
  word limit;
  vaddr_t base __attribute__((packed));
} ia32TblReg;


//! usual data/code segment descriptor
/*! used for data, code, tss and ldt
 */
struct ia32_segDescriptor {
    unsigned int limit_lo:16 PACKED;  //!< segment size (bits 0..15)
    unsigned int base_lo:16 PACKED;   //!< base address (bits 0..23)
    unsigned int base_me:8 PACKED;
    unsigned int type:5 PACKED;       //!< segment type 
  /*!< \see ia32_descrtype */
    unsigned int dpl:2 PACKED;        //!< object priviledge level
    unsigned int present:1 PACKED;    //!< is the segment present in memory ?
    unsigned int limit_hi:4 PACKED;   //!< segment size (bits 16..19)
    unsigned int flags:4 PACKED;      //!< miscellaneous flags
  /*!< \see ia32_descrflags */
    unsigned int base_hi:8 PACKED;    //!< base address (bits 24..31)
} PACKED; 

//! gate descriptor (call gate, interrupt gate, trap gate ...)
struct ia32_gateDescriptor{
  unsigned int offset_lo:16; //!< target offset (bits 0..15)
  unsigned int selector:16;  //!< target segment selector
  int :8;
  unsigned int type:5; //!< gate type
  /*!< \see ia32_descrtype */
  unsigned int dpl:2; //!< requested priviledge level to access
  unsigned int present:1; 
  unsigned int offset_hi:16; //!< target offset (bits 16..31)
}; 

//! segment descriptor structure
typedef union ia32_descriptor {
  struct ia32_segDescriptor seg;
  struct ia32_gateDescriptor gate;
  struct {
    unsigned int next:16; //!< next free zone
    unsigned int size:16; //!< table size (only for entry #0)
    kMutex lock; //!< access sharer 
  } free; //!< free descriptor table entry informations
  struct {
    unsigned int:32;
    unsigned int:8;
    unsigned int type:5;
    unsigned int dpl:2;
    unsigned int present:1;
  } any; //!< info used by both segment and gate.
  dword raw[2];
} ia32_descriptor;

//! main descriptor types
enum ia32_descrtype {
  IATYPE_FREE=0x00, //!< free entry (not intel standard)
  IATYPE_CODE=0x18, //!< code segment
  IATYPE_DATA=0x10, //!< datas segment
  IATYPE_LDT=0x02,  //!< local descriptor table
  IATYPE_TASKGATE=0x05, //!< task gate 32 bits
  IATYPE_RESERVED=0x08, //!< locked entry (not intel standard)
  IATYPE_TSS=0x09, //!< state segment for a task
  IATYPE_BUSYTSS=0x0B, //!< busy task state segment 
  IATYPE_TASKMASK=0x1D,
  IATYPE_CALLGATE=0x0C, 
  IATYPE_INTGATE=0x0E,
  IATYPE_TRAPGATE=0x0F,
  IATYPE_GATEMASK=0x14, //!< x is a gate iff x & GATEMASK == GATETEST
  IATYPE_GATETEST=0x04,
  IATYPE_CLASSMASK=0x18,
  IATYPE_DPL0=0x00,
  IATYPE_DPL1=0x20,
  IATYPE_DPL2=0x40,
  IATYPE_DPL3=0x60,
  IATYPE_DPLMASK=0x60,
};
//! valids types (tous les composants 32 bits)
#define IA_VALIDS 0xFFFFDA24
//! Check if a given type (i) is valid
/*! The validity check is performed by inspecting the ith bit of
 * IA_VALIDS constant
 */
#define ia_ValidType(i) (IA_VALIDS & (1<<i))
//! flags for data segments
enum ia32_dataflags {
  IADATA_EXPDOWN=0x04, //!< this segment expands downward
  IADATA_EXPUP=0,      //!< normal expand-up segment
  IADATA_RONLY=0,      //!< read only segment
  IADATA_RW=0x02,      //!< segment authorizes writing
  IADATA_ACCESSED=0x01,//!< accessed since last test.
};
//! flags for code segments
enum ia32_codeflags {
  IACODE_CONFORMING=0x04,//!< conforming code (adapt to the requester's DPL)
  IACODE_READABLE=0x02,  //!< code can be read as datas
  IACODE_EXECONLY=0,     //!< code can only be executed
  IACODE_ACCESSED=0x01, 
};

enum ia32_descrflags {
  IAFLAG_BIG=0x04, //!< 32 bits segments (default for Clicker)
  IAFLAG_GRAN1B=0, //!< 1 byte granularity (sizes up to 1Mb)
  IAFLAG_GRAN4K=0x08, //!< 4K granularity (sizes up to 4Gb)
  IAFLAG_AVL=0x01,
};

//===================================================================
// Macro for descriptor tables manips
//===================================================================

//! tells if a descriptor is a gate or a segment
/*! WARNING: we assume descriptor type is VALID.
 */
#define iaSeg_isGate(d) (((d)->any.type & IATYPE_GATEMASK)==IATYPE_GATETEST)
#define iaSeg_isFree(d) ((d)->any.type==0)
#define iaSeg_isCode(d) (((d)->any.type & IATYPE_CLASSMASK)==IATYPE_CODE)
#define iaSeg_isData(d) (((d)->any.type & IATYPE_CLASSMASK)==IATYPE_DATA)
#define iaSeg_isTask(d) (((d)->any.type & IATYPE_TASKMASK)==IATYPE_TSS)


//! gets back the "base address" of the segment (absolute)
static __inline__
dword iaSeg_base(ia32_descriptor *d)
{
  return (iaSeg_isGate(d)?0:d->seg.base_lo +
			(d->seg.base_me<<16) +
			(d->seg.base_hi<<24));
}

//! get back the type of the G/LDT entry
static __inline__
dword iaSeg_limit(ia32_descriptor *d)
{
  dword l;

  if (iaSeg_isGate(d)) return 0;
  l=d->seg.limit_lo+(d->seg.limit_hi<<16);
  return (d->seg.flags & IAFLAG_GRAN4K)?(l<<12)+0xfff:l;
}

//! get back the target selector of a gate
static  __inline__
dword iaSeg_selector(ia32_descriptor *d)
{
  return (iaSeg_isGate(d)?d->gate.selector:0);
}

//! get back the offset of a gate
/*! Task GAte don't have offset, and Intel asks us to leave a 0 value
 *  in that field.
 */
static __inline__
dword iaSeg_offset(ia32_descriptor *d)
{
  return (iaSeg_isGate(d)?(d->gate.offset_lo+(d->gate.offset_hi<<16)):0);
}

#ifdef __OBSOLETE__
//! more infos about a descriptor table
/*! thing this is deprecated.*/
typedef union segInfo{
  dword raw;
  pgSpace *ldtSpace; //!< for an LDT entry, get it's address space
  kThread *tid; //!< for a tss, get it's thread structure
} segInfo;
#endif


#ifndef __MODULE__
kStatus segSet(word ldt,word sel, enum ia32_descrtype type,...);
#endif

//! builds a code / data segment descriptor entry
/*! \param type: exact type (with flags) + DPL and present bit.
 *  \param flags: more flags (avl, granularity, big bit ...)
 */
static __inline__
kStatus segSetSegment(word ldt,word sel, vaddr_t base, dword size,
		      int type, int flags)
{
  if ((type & IATYPE_DATA) == IATYPE_DATA)
    return segSet(ldt,sel,type&IATYPE_DATA,base,size,type,flags);
  else {
    seterrno(KERR_PARAM);
    return FAIL;
  }
}

//! builds an LDT entry.
static __inline__
kStatus segSetLdt(word ldt, word sel, vaddr_t base, int nbentries, struct pgSpace *s)
{
  return segSet(ldt,sel,IATYPE_LDT,base,(nbentries*8)-1,s);
}

static __inline__
kStatus segSetTaskGate(word ldt, word sel, word target, int dpl)
{
  return segSet(ldt,sel,IATYPE_TASKGATE,target,dpl);
}
static __inline__
kStatus segSetCallGate(word ldt, word sel, word target, int dpl, void* offset)
{
  return segSet(ldt,sel,IATYPE_CALLGATE,target,offset,dpl);
}

#ifndef __MODULE__
int segGetType(word sel);
vaddr_t segGetBase(word sel);
int segGetSize(word sel);
word segSelect(word ldt);
kStatus segFree(word ldt, word idx);
kStatus segLock(word ldt, word sel);
kStatus segUnlock(word ldt, word sel);
kStatus segSet(word ldt, word sel, enum ia32_descrtype type,...);
void segTblInit(ia32_descriptor *tbl,int nbentries);

#endif


static __inline__ void setCurrTable(word ldt)
{
  asm volatile("lldt %0"::"r"(ldt));
}

static __inline__ dword _segLimit(dword sel)
{
  dword ret=0;
  asm volatile("lsl %1,%0":"=r"(ret):"g"(sel));
  return ret;
}

static __inline__ word segUser()
{
  word ret=0;
  asm volatile("mov %%fs,%0":"=g"(ret));
  return ret;
}


extern struct ia32_gateDescriptor* idtbase;
#define IDT idtbase

word createLdt(int nbentries);

#endif
