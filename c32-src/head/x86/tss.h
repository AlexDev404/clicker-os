#ifndef __X86_TSS_H
#define __X86_TSS_H

typedef unsigned int bit;

typedef union ia32Selector {
  struct {
    unsigned int rpl:2;
    unsigned int ti:1;
    unsigned int index:13;
    int:16;
  } ia;
  word raw;
} ia32Selector;

typedef enum ia32Flags {
  IA32_INITFLAGS=2,     //!< default eFlags value
  IA32_CARRY=1,
  IA32_PARITY=4,
  IA32_AUXILIARY=0x10,
  IA32_ZERO=0x40,
  IA32_SIGN=0x80,
  IA32_TRAP=0x100,      //!< step by step mode
  IA32_INTERRUPT=0x200, //!< interrupts disable
  IA32_DIRRECTION=0x400,
  IA32_OVERFLOW=0x800,
  IA32_IOPL=0x3000,
  IA32_NESTED=0x4000,   //!< nested task call
  IA32_RESUME=0x10000,  
  IA32_V86=0x20000      //!< virtual mode engaged.
} ia32Flags;



typedef struct ia32Regs {
  dword eax, ecx, edx, ebx;
  dword esp, ebp, esi, edi;
} ia32Regs;
    
typedef struct ia32Tss {
  ia32Selector back;  //!< lien arrière 
  dword esp0;      
  ia32Selector ss0;
  dword esp1;
  ia32Selector ss1;
  dword esp2;
  ia32Selector ss2;
  dword cr3;          //!< base du répertoire de pages.
  dword eip;          //!< pointeur de programme.
  ia32Flags eflags:32;
  ia32Regs regs;
  
  ia32Selector es;
  ia32Selector cs;
  ia32Selector ss;
  ia32Selector ds;
  ia32Selector fs;
  ia32Selector gs;
  ia32Selector ldt;

  bit T:1;int:15;
  word iobase;
  byte extends[0];
} ia32Tss;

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
