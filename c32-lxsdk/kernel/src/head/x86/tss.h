/****************************************************************
 ** Architecture-dependent structure of a task.                **
 **------------------------------------------------------------**
 ** See your Intel Manual for more information about all these **
 **------------------------------------------------------------**
 ** Initial release : pype @ ??.04.01                          **
 ** Last change : pype @ 30.05.02 - ready for xlr8 ?           **
 ****************************************************************/



#ifndef __X86_TSS_H
#define __X86_TSS_H

#define SYS_TSS 0x38    //!< TSS used when initializing. (known by SOS)
#define TRASH_TSS 0x40  //!< TSS to be used for special actions when the effective TSS must not be modified (known as the Trash TSS).

typedef unsigned int bit;

//! This is the internals of an IA-32 segment selector
typedef union ia32Selector {
  struct {
    unsigned int rpl:2; //!< requestor priviledge level
    unsigned int ti:1;  //!< 1 for a LDT selector, 0 for GDT.
    unsigned int index:13; //!< index within the table.
    int:16; //!< padding
  } ia; //!< use it as a IA-32 defined bitfield
  word raw; //!< use it as a raw number.
} ia32Selector;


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



typedef struct ia32Regs {
  dword eax, ecx, edx, ebx;
  dword esp, ebp, esi, edi;
} ia32Regs;
    
typedef struct ia32Tss {
  ia32Selector back;  //!< backward link to the caller TSS
  dword esp0;         //!< where to start the stack on interrupt.
  /*!< this field, together will ss0, will define the initial parameters
   *   of the stack when receiving an IRQ/INT xx/EXC request from non-0 DPL
   *   ring.
   */
  ia32Selector ss0; //!< stack segment for the DPL0 handlers (see esp0)
  dword esp1;
  ia32Selector ss1;
  dword esp2;
  ia32Selector ss2;
  dword cr3;          //!< page directory base physical address
  dword eip;          //!< program counter
  ia32Flags eflags:32;
  ia32Regs regs;
  
  ia32Selector es;
  ia32Selector cs;
  ia32Selector ss;  //!< the current stack segment.
  ia32Selector ds;
  ia32Selector fs;
  ia32Selector gs;
  ia32Selector ldt;

  bit T:1;int:15;
  word iobase;
  byte extends[0];
} ia32Tss;


/*! this structures describes what needs to be stored in a thread to 
 *  restore the execution context of that thread into a given TSS.
 */
typedef struct kCpuCtx {
  dword esp; //!< current running stack top
  ia32Selector ss; //!< segment of the system stack (=ss)
  dword esp0; //!< current running stack base
  ia32Selector ss0;
} kCpuCtx;

/*! an HAL function that will store the architecture informations from the
 *  current CPU state into the CPU context before a task/stack switch is done
 * Only save level 0 parameters: actual registers are saved by stack_switch
 */
static __inline__ void kSaveCpuCtx(kCpuCtx *ctx, ia32Tss *tss)
{
  ctx->esp0=tss->esp0;
  ctx->ss0=tss->ss0;
}

/*! an HAL function that will restore the architecture informations from the
 *  a CPU context into the CPU task state before a task/stack switch is done
 * Also needs to restore the actual registers parameters.
 */
static __inline__ void kRestoreCpuCtx(ia32Tss *tss, kCpuCtx *ctx)
{
  tss->esp0=ctx->esp0;
  tss->ss0=ctx->ss0;
  tss->ss=ctx->ss;
  tss->regs.esp=ctx->esp;
}



static __inline__ word kCurrentTask()
{
  word ret;
  asm volatile("str %0":"=r" (ret));
  return ret;
}

static __inline__ void kUseTrashTask()
{
  word trash=0x40;
  asm volatile("ltr %0"::"r"(trash));

}

#endif
