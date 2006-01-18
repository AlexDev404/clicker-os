/***********************************************************************
 * VM 86 support code.                                                **
 *--------------------------------------------------------------------**
 * Base code for installation of VM86 task and helper function for    **
 * BIOS invocation from protected mode .                              **
 *                                                                    **
 * For legalese, check out the included GPL license.                  **
 *--------------------------------------------------------------------**
 * Initial release : OLSlib, The OS Construction Kit, 1.6.2000        **
 *    idea by Luca Abeni & Gerardo Lamastra.                          **
 *    OSLib is distributed under the GPL License.                     **
 *                                                                    **
 * Porting to Clicker32 by Pype on 25.02.05                           **
 * 16.03.05: pype -- Added a monitor for INT nn support and IO errors **
 * 18.01.06: pype -- need to fix IVT access routines against Kicker   **
 ***********************************************************************/

/* File: Vm86.C
 *	   			
 * VM86 mode switch routines!
 * This is basically an alternative way of invoking the
 * BIOS service routines; it is very useful to support
 * native VBE compliant Video card, without writing an explicit driver
 */



@plugin "symbols.pl"

#include <api/kernel.api>
#include <sys/global.h>
#include <x86/tss.h>
#include <x86/descrtbl.h>
#include <sys/display.h>
#include <sys/kalloc.h>
#include <sys/interrpt.h>
#include <mem/paging.h>

#include <sys/sched.h> // for debug purposes.
extern kDispatcher sysDispatcher;

#include "oslib.h"
#include "ctxsw.c"
#include "vm86.h"

#define VM86_STACK_SIZE 1024 

static struct {
    TSS t;
    DWORD io_map[2048];
} *vm86_TSS;
static LIN_ADDR vm86_stack=INV_VADDR;
static LIN_ADDR vm86_iretAddress;


DWORD *GLOBesp;


static BYTE vm86_retAddr[] = { 0xcd, 0x38};	/* int 48h		*/
//static BYTE vm86_retAddr[]={0xeb, 0xfe}; for test purposes, make it loop in VM mode.
WORD X_VM86_TSS;

vaddr_t DOS_alloc(unsigned size) {
  
  void* ptr=kealloc(KMEM_DOS|KMEM_ALIGNED,PG_ALNUP(size),4096);
  vaddr_t va=l2a(ptr);
  pgSetMap(va,PG_ALNUP(va+size),NULL,PGMAP_READWRITE);
  return va;
}

CONTEXT backward;


/* This is the return point from V86 mode, called through int 0x48 
 * (see vm86-exc.s). We double check that this function is called in
 * the V86 TSS. Otherwise, Panic!!!
 */
void vm86_return(DWORD *tos)
{
    CONTEXT c = get_TR();

    DWORD cs,eip;
    DWORD* esp;
    DWORD a;
/*    sign("Gotta code=%d [0 called from GPF/1 int 0x48]\n",code);*/

    DbPid=kCurrentTask();
    enter(DBIO,"VM86::return");

    if (c == X_VM86_TSS) {
	GLOBesp = tos;

	sign("VMReturn TSS CS=%x IP=%x\n",vm86_TSS->t.cs,vm86_TSS->t.eip);
        sign("Switching to %x\n", backward);
	a = (DWORD)(vm86_iretAddress);
    	cs = (a & 0xFF000) >> 4;
    	eip = (a & 0xFFF);
	sign("Real-Mode Address is CS=%x IP=%x Linear=%x\n",cs,eip,a);
	esp = tos;
	sign("Stack frame: %x %x %x\n", 
		esp, vm86_TSS->t.esp0, vm86_TSS->t.regs.esp);
	sign("%x ",*(esp));		/* bp */
	sign("%x ",*(esp+4));	/* eip */
	sign("%x ",*(esp+8));	/* 0x0d */
	sign("%x\n",*(esp+12));	/* error code */

/* The error code is given by the selector causing shifted and or-ed with
   3 bits: [LDT/GDT | IDT | Ext/Int]
   If IDT == 1 -> the fault was provoked bu an interrupt (Internal if the
   Ext/Int bit is 0, External if the bit is 1)
   Else the LDT/GDT bit shows if the selector belongs to the LDT (if 1)
   or GDT (if 0)  
*/
	sign("%x ",*(esp+16));	/* EIP of faulting instr */
	sign("%x ",*(esp+20));	/* CS of faulting instr*/
	sign("%x ",*(esp+24));	/* EFLAGS*/
	sign("%x\n",*(esp+28));	/* old ESP*/
	sign("%x ",*(esp+32));	/* old SS*/
	sign("%x ",*(esp+36));	/* old ES*/
	sign("%x ",*(esp+40));	/* old DS*/
	sign("%x\n",*(esp+44));	/* old FS*/
	leave();
	{
   	  kMutex interrupts;
	  kSysLock(&interrupts);
	  farJmp(0,backward);
	  kSysUnlock(&interrupts);
	}
    }

    fatal("halting: handler called with wrong context");
}

extern void vm86_exc(void);

/* Just a debugging function; it dumps the status of the TSS */
void vm86_dump_TSS(void)
{
  BYTE acc=-1,gran=-1;
  DWORD base,lim=-1;
    sign("vm86_TSS.t dump\n");
    sign("Flag: %x\n",vm86_TSS->t.eflags);
    sign("SS: %4x SP:%x\n", vm86_TSS->t.ss,vm86_TSS->t.regs.esp);
    sign("Stack0: %4x:%x\n",vm86_TSS->t.ss0,vm86_TSS->t.esp0);
    sign("Stack1: %4x:%x\n",vm86_TSS->t.ss1,vm86_TSS->t.esp1);
    sign("Stack2: %4x:%x\n",vm86_TSS->t.ss2,vm86_TSS->t.esp2);
    sign("CS: %4x IP: %x",vm86_TSS->t.cs, vm86_TSS->t.eip);
    sign("DS: %4x\n",vm86_TSS->t.ds);
    base = segGetBase(X_VM86_TSS);
    sign("Base : %x Lim : %x Acc : %x Gran %x\n",
		    base,lim,(unsigned)(acc),(unsigned)(gran));
}

kStatus vm86_init(void)
{
    /* First of all, we need to setup a GDT entries to
     * allow vm86 task execution. We just need a free 386 TSS, which
     * will be used to store the execution context of the virtual 8086
     * task
     */

    enter(DBINIT,"VM86::init()");
    /** iirc. somewhere in intel specs, it's said that TSS doesn't like
     *  to be over 2 different pages. let's make it apart.
     */
    vm86_TSS=kealloc(KMEM_KERNEL|KMEM_ALIGNED,sizeof(*vm86_TSS),4096);
    if (!vm86_TSS) errlog(KLOG_SEVERE,0,"failed to create VM86 tss");
    memset(vm86_TSS,0,sizeof(*vm86_TSS));
    X_VM86_TSS=segSelect(0);
    segSet(0,X_VM86_TSS,IATYPE_TSS,l2a(vm86_TSS), sizeof(*vm86_TSS),IAFLAG_GRAN1B);

    irqInstallHandler(0x38,vm86_exc,3);
    segUnlock(0,X_VM86_TSS);
    sign("GDT & IDT set up (TSS=0x%4x)\n",X_VM86_TSS);

    /* Prepare a real-mode stack, obtaining it from the
     * DOS memory allocator!
     * 8K should be OK! Stack top is vm86_stack + SIZE!
     */
    vm86_stack = DOS_alloc(VM86_STACK_SIZE*2);
    sign("DOS stack allocated: @%x\n",vm86_stack);
    vm86_stack += VM86_STACK_SIZE/2;


    /* Create a location of DOS memory containing the 
     * opcode sequence which will generate a GPF 
     * We use the privileged instruction hlt to do it
     */
    vm86_iretAddress = DOS_alloc(sizeof(vm86_retAddr));
    memcpy(a2l(vm86_iretAddress),vm86_retAddr,sizeof(vm86_retAddr));

    sign("PM reentry linear address=%x\n",vm86_iretAddress);

    /* Zero the PM/Ring[1,2] ss:esp; they're unused! */
    vm86_TSS->t.esp1 = 0;
    vm86_TSS->t.esp2 = 0;
    vm86_TSS->t.ss1.raw = 0;
    vm86_TSS->t.ss2.raw = 0;
    /* Use only the GDT */
    vm86_TSS->t.ldt.raw = 0;
    /* No paging activated */
    vm86_TSS->t.cr3 = pgGetDirectoryAddress();
    vm86_TSS->t.T = 0;
    /* Yeah, free access to any I/O port; we trust BIOS anyway! */
    /* Here is the explanation: we have 65536 I/O ports... each bit
     * in the io_map masks/unmasks the exception for the given I/O port
     * If the bit is set, an exception is generated; otherwise, if the bit
     * is clear, everythings works fine...
     * Because of alignment problem, we need to add an extra byte all set
     * to 1, according to Intel manuals
     */

    sign("filling in the VM86 iomap %x\n", vm86_TSS->io_map);
    vm86_TSS->t.iobase = sizeof(TSS);
    //    for (i = 0; i < 2047; i++) vm86_TSS->io_map[i] = 0;
    vm86_TSS->io_map[2047] = 0xFF000000;

    sign("all done ;)");
    return intleave(SUCCESS);
}

int vm86_callBIOS(int service,X_REGS16 *in,
		  X_REGS16 *out,X_SREGS16 *s)
{
    DWORD vm86_tmpAddr;
    DWORD vm86_flags, vm86_cs,vm86_ip;
    LIN_ADDR vm86_stackPtr;
    DWORD IRQTable_entry;
    /* TSS optional section */
    BYTE  vm86_stack0[VM86_STACK_SIZE];

    enter(DBINIT,"vm86::bios");
    
    if (service < 0x10 || in == NULL) 
      errsign(KERR_PARAM, "invalid service INT %xh",service);

    if (vm86_TSS->t.iobase != 0x68) {
      log(KLOG_PANIC,0,"VM86 iobase has changed to %x!\n",
	     vm86_TSS->t.iobase);
      fatal("memory garbage ...");
    }
    
    sign("setup stack ... ");
    /* Setup the stack frame */
    vm86_tmpAddr = (DWORD)(vm86_stack);
    vm86_TSS->t.ss.raw = (vm86_tmpAddr & 0xFF000) >> 4;
    vm86_TSS->t.regs.ebp = vm86_TSS->t.regs.esp = (vm86_tmpAddr & 0x0FFF)
      + VM86_STACK_SIZE - 6;
    /* Build an iret stack frame which returns to vm86_iretAddress */
    vm86_tmpAddr = (DWORD)(vm86_iretAddress);
    vm86_cs = (vm86_tmpAddr & 0xFF000) >> 4;
    vm86_ip = (vm86_tmpAddr & 0xFFF);
    vm86_flags = IA32_INTERRUPT;/*0; /* CPU_FLAG_VM | CPU_FLAG_IOPL; */
    vm86_stackPtr = vm86_stack + VM86_STACK_SIZE;
    lmempokew(vm86_stackPtr-6,vm86_ip);
    lmempokew(vm86_stackPtr-4,vm86_cs);
    lmempokew(vm86_stackPtr-2,vm86_flags);

    sign("Stack: %x SS: %x SP: %x\n",
	    vm86_tmpAddr + VM86_STACK_SIZE,(DWORD)vm86_TSS->t.ss.raw,vm86_TSS->t.regs.esp);

    /* Wanted VM86 mode + IOPL = 3! */
    vm86_TSS->t.eflags = IA32_V86 | IA32_IOPL | IA32_INTERRUPT | IA32_INITFLAGS;
    /* Preload some standard values into the registers */
    vm86_TSS->t.ss0 = getSysGlocals()->thread->ptrTss->ss0;
    vm86_TSS->t.ldt = getSysGlocals()->thread->ptrTss->ldt;
    vm86_TSS->t.esp0 = (DWORD)&(vm86_stack0[VM86_STACK_SIZE-1]); 
    
    
    sign("filling up registers with %x", in);
    /* Copy the parms from the X_*REGS structures in the vm86 TSS */
    vm86_TSS->t.regs.eax = (DWORD)in->x.ax;
    vm86_TSS->t.regs.ebx = (DWORD)in->x.bx;
    vm86_TSS->t.regs.ecx = (DWORD)in->x.cx;
    vm86_TSS->t.regs.edx = (DWORD)in->x.dx;
    vm86_TSS->t.regs.esi = (DWORD)in->x.si;
    vm86_TSS->t.regs.edi = (DWORD)in->x.di;
    /* IF Segment registers are required, copy them... */
    if (s != NULL) {
        vm86_TSS->t.es.raw = (WORD)s->es;
        vm86_TSS->t.ds.raw = (WORD)s->ds;
    } else {
        vm86_TSS->t.ds = vm86_TSS->t.ss;
        vm86_TSS->t.es = vm86_TSS->t.ss; 
    }
    vm86_TSS->t.gs = vm86_TSS->t.ss; 
    vm86_TSS->t.fs = vm86_TSS->t.ss; 
    /* Execute the BIOS call, fetching the CS:IP of the real interrupt
     * handler from 0:0 (DOS irq table!)
     * TODO: fix this !
     */
      
    IRQTable_entry = peek(0x18,a2l(service*sizeof(DWORD)));
    vm86_TSS->t.cs.raw = (IRQTable_entry & 0xFFFF0000) >> 16;
    vm86_TSS->t.eip = IRQTable_entry & 0x0000FFFF;
    
    sign("CS:%4x IP:%x\n", vm86_TSS->t.cs, vm86_TSS->t.eip);

    {
      /* since clicker dispatches _threads_ we need to make sure the 
       * current thread will return to the proper TSS if interrupted
       * while in VM86 mode.
       */
      kMutex interrupts;

      kThread*         self=getSysGlocals()->thread;
      kThreadState oldstate=self->stat;
      TSS*           oldtss=self->ptrTss;

      kSysLock(&interrupts);
      kaStep("changing TSS_ID for thread %x from %4x to %4x",
	  self,self->TSS_ID, X_VM86_TSS);
      self->TSS_ID= X_VM86_TSS;
      self->ptrTss= &vm86_TSS->t;
      self->stat |= KT_TSSOWNER;

      backward = kCurrentTask();

      farJmp(0,X_VM86_TSS);
      
      self->TSS_ID=backward;
      self->ptrTss=oldtss;
      self->stat  =oldstate;
      kSysUnlock(&interrupts);
    }

    DbPid=kCurrentTask();
    sign("I am back...\n");
    anykey();
    asm volatile("nop":::"%eax","%ecx","%edx","%ebx","%esi","%edi");
    sign("TSS CS=%4x IP=%x\n", vm86_TSS->t.cs, vm86_TSS->t.eip);
    { char *xp = (char *)(vm86_iretAddress + 0xe);
      sign("PM reentry linear address=%x\n", vm86_iretAddress);
      sign("Executing code: %x ",(unsigned char)(*xp)); xp++;
      sign("%x\n",(unsigned char)(*xp));}

    /* Send back in the X_*REGS structure the value obtained with
     * the real-mode interrupt call
     */
    if (out != NULL) {

      sign("%x,", (WORD)*(GLOBesp));
      sign("D %x,", (WORD)*(GLOBesp+1)); /*EDI*/
      sign("S %x,", (WORD)*(GLOBesp+2)); /*ESI*/
      sign("Bp%x\n", (WORD)*(GLOBesp+3)); /*EBP*/
      sign("Sp%x,", (WORD)*(GLOBesp+4)); /*ESP*/
      sign("b %x,", (WORD)*(GLOBesp+5)); /*EBX*/
      sign("d %x\n", (WORD)*(GLOBesp+6)); /*EDX*/

      out->x.ax = (WORD)*(GLOBesp + 8);
      out->x.bx = (WORD)*(GLOBesp + 5);
      out->x.cx = (WORD)*(GLOBesp + 7);
      out->x.dx = (WORD)*(GLOBesp + 6);
      out->x.si = (WORD)*(GLOBesp + 2);
      out->x.di = (WORD)*(GLOBesp + 1);
      out->x.cflag = (WORD)*(GLOBesp);
    }
    if (s != NULL) {
      s->es = vm86_TSS->t.es.raw;
      s->ds = vm86_TSS->t.ds.raw;
    }

    return intleave(SUCCESS);
}

irqHandler gpfMonitor={pname:"vm86 monitor"};

unsigned char v_fetch(excV86State *cpu) {
  vaddr_t ip=cpu->cs*16 + cpu->eip;
  cpu->eip++;
  return *(unsigned char*)a2l(ip);
}

void v_push(excV86State *cpu, word val) {
  vaddr_t sp=cpu->vss*16 + cpu->vsp;
  *(word*)a2l(sp-2)=val;
  cpu->vsp-=2;
}

int gpfMonitorHandler (int no, void* data) 
{
  excV86State *cpu=(excV86State*) no;
  unsigned char opcode;
  
  if (cpu->flags&IA32_V86) {

    if (kCurrentTask()!=X_VM86_TSS)
      log(KLOG_SEVERE,0,"only TSS%4x should be operating from VM mode",X_VM86_TSS);

    kaStep("exception from VM86 detected: vstack=%4x:%4x",
	cpu->vss,cpu->vsp);
    switch (opcode=v_fetch(cpu)) {
    case 0xcd: {
      /* this is INT nn instruction */
      unsigned char intno=v_fetch(cpu);
      DWORD IRQTable_entry;
    
      kaStep("INT%2x requested ... fixing", intno);
      v_push(cpu,cpu->flags);
      v_push(cpu,cpu->cs);
      v_push(cpu,cpu->eip);
      kaStep("INT%2x return to %4x:%4x, vstack=%4x:%4x",
	  intno, cpu->cs, cpu->eip, cpu->vss, cpu->vsp);
      /* Execute the BIOS call, fetching the CS:IP of the real interrupt
       * handler from 0:0 (DOS irq table!)
       */
      IRQTable_entry = peek(0x18,a2l(intno*sizeof(DWORD)));
      cpu->cs = (IRQTable_entry & 0xFFFF0000) >> 16;
      cpu->eip= IRQTable_entry & 0x0000FFFF;
      kaStep("forwarding code to %4x:%4x",cpu->cs,cpu->eip);
      return SUCCESS;
    }
      
    case 0xe4 ... 0xe7:
    case 0x6C ... 0x6F:
    case 0xEC ... 0xEF:
      {
	/* this is IN/OUT instructions. They should warn us, actually ... */
	log(KLOG_SEVERE,0,"caught IN/OUT instruction for port %4x [%x]\n"
	    "io_map(%x+%4x) [%2x %2x %2x %2x] %x",
	    cpu->edx,vm86_TSS->io_map[cpu->edx>>5],
	    segGetBase(X_VM86_TSS),vm86_TSS->t.iobase,
	    opcode,v_fetch(cpu),v_fetch(cpu),v_fetch(cpu),l2a(vm86_TSS));
	break;
      }
    default:
      log(KLOG_SEVERE,0,"vm86 monitor doesn't know about opcode %2x",opcode);
      break;
    }
  }
  return FAIL;
}


kStatus vm86_prepare()
{
  enter(DBINIT,"vm86::prepare()");

  sign("initializing VM86\n");
  vm86_init();

  irqSetHandler(exc(GENERAL_PROTECTION_FAILURE),&gpfMonitor,
		gpfMonitorHandler,NULL,
		IRQ_ACTIVE|IRQ_MAYBLOCK|IRQ_EXCEPTION,IRQ_PHIGH);

  sign("modifying BIOS attributes\n");
  /* Allow user-mode access to BIOS stuff ...
   */
  pgSetMap(0xA0000,0xC0000,NULL,PGMAP_READWRITE);
  pgSetMap(0xC0000,0x100000,NULL,PGMAP_EXECUTE);
  pgSetMap(0,0x1000,NULL,PGMAP_READWRITE);

  return intleave(SUCCESS);
}
