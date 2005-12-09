#ifndef __CPU_H
#define __CPU_H

/*********************************************************************
 ** This file collects all the 'interresting' constants for the CPU **
 ** according to the Intel manuals.                                 **
 ** This is public domain, offered for Mega-Tokyo Community ;)      **
 **-----------------------------------------------------------------**
 ** Initial release : Pype - april 2004                             **
 *********************************************************************/

//! exceptions description.
/*! \see System Programming Guide, Chapter 5, section 3.1, table 5-1
 */
enum cpuException {
  CPU_DIVIDE_ERROR,     // no error code
  CPU_DEBUG,            // nec
  CPU_NMI,              // nec
  CPU_BREAKPOINT,       // nec
  CPU_OVERFLOW,         // nec
  CPU_BOUND_EXCEED,     // nec
  CPU_INVALID_OPCODE,   // nec
  CPU_NO_MATH,          // nec
  CPU_DOUBLE_FAULT,     // zero error code
  CPU_MATH_SEGMENT,     // nec
  CPU_INVALID_TSS,      // error code = tss
  CPU_SEGMENT_NOT_PRESENT, // error code = missing segment
  CPU_STACK_FAULT,      // error code = faulty selector
  CPU_GENERAL_PROTECTION, // error code = faulty selector
  CPU_PAGE_FAULT,       // error code = ?
  CPU_FLOAT_ERROR=16,   // nec
  CPU_ALIGNMENT,        // zec
  CPU_MACHINE,          // nec
  CPU_SIMD_ERROR,       
};

typedef struct floatCpuState {
  byte raw[108];
} floatCpuState;

static inline void floatCpuSave(floatCpuState* target)
{
  asm volatile("fnsave %0"::"m"(*target));
}

static inline void floatCpuInit()
{
  asm volatile("fninit");
}

static inline void floatCpuRestore(floatCpuState* target)
{
  asm volatile("frstor %0"::"m"(*target));
}

//! describes the stack structure in case of an exception.
/*! shouldn't this be in x86/cpu.h ??
 */
typedef struct excCpuState{
  dword es,ds,fs,gs,ss;
  dword edi,esi,ebp,esp,ebx,edx,ecx,eax;
  dword number,errcode;
  dword eip,cs,flags;
} excCpuState;

typedef struct excV86State{
  dword _gs, _fs, _ds, _es, _ss; //hand-pushed useless values
  dword edi,esi,ebp,esp,ebx,edx,ecx,eax;
  dword number, errcode;
  dword eip, cs, flags;
  dword vsp, vss, ves, vds, vfs, vgs;
} excV86State;


//! defines the 'machine status' flags.
typedef enum ia32Flags {
  IA32_INITFLAGS=         2,   //!< default eFlags value
  IA32_CARRY=             1,
  IA32_PARITY=            4,
  IA32_AUXILIARY=      0x10,
  IA32_ZERO=           0x40,
  IA32_SIGN=           0x80,
  IA32_TRAP=          0x100,   //!< step by step mode
  IA32_INTERRUPT=     0x200,   //!< interrupts disable
  IA32_DIRRECTION=    0x400,
  IA32_OVERFLOW=      0x800,
  IA32_IOPL=         0x3000,
  IA32_NESTED=       0x4000,   //!< nested task call (i.e. a retf or iret will switch tasks)
  IA32_RESUME=      0x10000,  
  IA32_V86=         0x20000,   //!< virtual mode engaged.
  IA32_ALIGN=       0x40000,   //!< enable alignment check memory references
  IA32_VIF=         0x80000,   //!< virtual interrupt flag (image of IF)
  IA32_VIP=        0x100000,   //!< pending virtual interrupt
  IA32_ID=         0x200000,   //!< supports CPUID if modifiable.
} ia32Flags;


enum cr0_bits {
  CR0_PE=1, //!< protected mode enabled (do *not* touch this)
  CR0_MP=2, //!< math coprocessor present (read only iirc)
  CR0_EM=4, //!< emulates math
  CR0_TS=8, //!< task switch occured
  CR0_ET=0x10, //!< 387 Dx processor present if set.
  CR0_NE=0x20, //!< Numeric Error 
  CR0_WP=0x10000, //!< enables page writing protection at system level
  CR0_AM=0x40000, //!< alignment mask
  CR0_NW=0x20000000, //!< cache control: no write
  CR0_CD=0x40000000, //!< cache control: cache disabled
  CR0_PG=0x80000000, //!< paging support enabled
};

enum cr3_bits {
  CR3_PWT=0x8,   //!< page write through (for TLB)
  CR3_PCD=0x10,  //!< page cache disabled (no TLB ?)
};

enum cr4_bits {
  CR4_VME=1, //!< Virtual Mode Extensions
  CR4_PVI=2, //!< Pending Virtual Interrupt flag
  CR4_TSD=4, //!< Time Stamp Disable (only ring0 uses RDTSC)
  CR4_DE =8, //!< Debug Extensions
  CR4_PSE=0x10, //!< page size extension (4MB pages activated)
  CR4_PAE=0x20, //!< physical address extension (up to 36-bits of phys addr.)
  CR4_MCE=0x40, //!< machine check extension
  CR4_PGE=0x80, //!< Page Global Enable.
  CR4_PCE=0x100, //!< Performance Monitoring Counter Enable
  CR4_OSFXSR=0x200, //!< OS Support for FXSAVE and FXRSTOR
  CR4_OSXMMEXCPT=0x400, //!< OS Support for unmasked SIMD FP exceptions
};
  
enum cpuid_requests {
  CPUID_GETVENDORSTRING,
  CPUID_GETFEATURES,  // get stepping (eax) and features (edx)
  CPUID_GETTLB,
  CPUID_GETSERIAL,

  CPUID_INTELEXTENDED=0x80000000,
  CPUID_INTELFEATURES,
  CPUID_INTELBRANDSTRING,
  CPUID_INTELBRANDSTRINGMORE,
  CPUID_INTELBRANDSTRINGEND,
};
    
/* Flags. */
#define CPUID_FLAG_FPU          0x1             /* Floating Point Unit. */
#define CPUID_FLAG_VME          0x2             /* Virtual Mode Extensions. */
#define CPUID_FLAG_DE           0x4             /* Debugging Extensions. */
#define CPUID_FLAG_PSE          0x8             /* Page Size Extensions. */
#define CPUID_FLAG_TSC          0x10            /* Time Stamp Counter. */
#define CPUID_FLAG_MSR          0x20            /* Model-specific registers. */
#define CPUID_FLAG_PAE          0x40            /* Physical Address Extensions. */
#define CPUID_FLAG_MCE          0x80            /* Machine Check Exceptions. */
#define CPUID_FLAG_CXCHG8       0x100           /* Compare and exchange 8-byte. */
#define CPUID_FLAG_APIC         0x200           /* On-chip APIC. */
#define CPUID_FLAG_SEP          0x800           /* Fast System Calls. */
#define CPUID_FLAG_MTRR         0x1000          /* Memory Type Range Registers. */
#define CPUID_FLAG_PGE          0x2000          /* Page Global Enable. */
#define CPUID_FLAG_MCA          0x4000          /* Machine Check Architecture. */
#define CPUID_FLAG_CMOV         0x8000          /* Conditional move-instruction. */
#define CPUID_FLAG_PAT          0x10000         /* Page Attribute Table. */
#define CPUID_FLAG_PSE36        0x20000         /* 36-bit Page Size Extensions. */
#define CPUID_FLAG_PSN          0x40000         /* Processor Serial Number. */
#define CPUID_FLAG_CLFL         0x80000         /* CLFLUSH - fixme? */
#define CPUID_FLAG_DTES         0x200000        /* Debug Trace and EMON Store MSRs. */
#define CPUID_FLAG_ACPI         0x400000        /* Thermal Cotrol MSR. */
#define CPUID_FLAG_MMX          0x800000        /* MMX instruction set. */
#define CPUID_FLAG_FXSR         0x1000000       /* Fast floating point save/restore. */
#define CPUID_FLAG_SSE          0x2000000       /* SSE (Streaming SIMD Extensions) */
#define CPUID_FLAG_SSE2         0x4000000       /* SSE2 (Streaming SIMD Extensions - #2) */
#define CPUID_FLAG_SS           0x8000000       /* Selfsnoop. */
#define CPUID_FLAG_HTT          0x10000000      /* Hyper-Threading Technology. */
#define CPUID_FLAG_TM1          0x20000000      /* Thermal Interrupts, Status MSRs. */
#define CPUID_FLAG_IA64         0x40000000      /* IA-64 (64-bit Intel CPU) */
#define CPUID_FLAG_PBE          0x80000000      /* Pending Break Event. */



static inline void cpuid(int code, dword *a, dword *d) {
  asm volatile("cpuid":"=a"(*a),"=d"(*d):"0"(code):"%ebx","%ecx");
}

static inline int cpuid_string(int code, dword where[4]) {
  int highest;
  asm volatile("cpuid":"=a"(*where),"=b"(*(where+1)),
	       "=c"(*(where+2)),"=d"(*(where+3)):"0"(code));
  return highest;
}

/*! for each supported "register", this macro creates
 *  - r<reg>() which returns the register
 *  - w<reg>(value) which sets the register to a value
 *  - s<reg>(value) which sets bits (register=register|value)
 *  - c<reg>(value) which clears bits (register=register&~value)
 */

#define mk_register(size,reg) \
static inline size r##reg() {\
  size r;\
  asm volatile("mov %%" #reg ",%0":"=r"(r));\
  return r;\
}\
static inline void w##reg(size v) {\
  asm volatile("mov %0,%%" #reg::"r"(v));\
}\
static inline void s##reg(size v) {\
  size r=r##reg();\
  w##reg(r|v);\
}\
static inline void c##reg(size v) {\
  size r=r##reg();\
  w##reg(r&(~v));\
}\

mk_register(dword,cr0)
mk_register(dword,cr2)
mk_register(dword,cr3)
mk_register(dword,cr4)

     // actual code in core/kernel.asm
void farCall(dword offset, word segment);
void farJmp(dword offset, word segment);


#endif
