/**************************************************************
 ** Interruption management:                                 **
 **----------------------------------------------------------**
 ** Sets & process handlers lists for irq and exceptions.    **
 ** IRQ_USER not yet supported.                              **
 **----------------------------------------------------------**
 ** Initial release: Pype -- 28/08/00                        **
 ** Last change : Pype - 08.02.01 -- SLANG commands added    **
 **   Pype - 18.03.01 -- exception infos on log              **
 **   Pype - 05.04.01 -- earlier nestexc detect              **
 **   Pype - 17.04.01 -- irqLock when set/remove handlers    **
 **  Installing a handler automatically unmask irq           **
 ** Last Debug  : Pype - 05.03.01 -- IRQ_BLOCKLEVEL makes    **
 **     processExcList loops :(                              **
 *************************************************************/
@plugin "symbols.pl"
//#define __PARANOIA__

#include <sys/global.h>
#include <sys/interrpt.h>
#include <sys/display.h>
#include <sys/sos.h>
#include <sys/error.h>
#include <sys/mutex.h>
#include <sys/io.h>
#ifdef __IA32__
#include <x86/descrtbl.h>
#include <x86/paging.h>
#endif

#ifdef __PARANOIA__
#define parano(x) if (x)
#else
#define parano(x) if (0)
#endif


extern console logCon;
extern int switching;
extern int initLevel;

kMutex irqLock;

#define NESTED_EXCEPTIONS_THRESHOLD 2

//------------------------------------------------------------
//! indicates wether an exception is pending or not
/*! this is used to avoid nested exception that may lead to 
 *  system crashes.
 *///---------------------------------------------------------
int nestedexc=0;
int interrupting=0;
int unlocked=0;

char maskedInterrupts[2];
void irqDumpState(excCpuState *st);
int SystemCrash=0;


#ifdef __PARANOIA__
void* backup_list[48];
#else
void* backup_list[1];
#endif

void irqCheckEnabled(int no);


//--------------------------------------------------------------
/*! This function is called when an interrupt (irq-type) occurs.
 *  We then retrieve the list of handlers associated to that irq
 *  and then process each handler until we find a "Block" or the
 *  end of the queue.
 * \param no: the number of the IRQ: 0=clock, 1=kb (fr08 :), ...
 *///-----------------------------------------------------------

void processIrqList(int no)
{
  irqHandler *p;
  interrupting++;
  unlocked=0;

  enter((no>2)?DBINT|DBMISC:-1,"processIrqList");
  sign("interrupt %i",no);
  for(p=irqListHead(irq(no));p;p=p->next) {
    int r=0;
    irqFlags f=p->info.flags;
    sign("handler @%x:",p);

    if (p->info.priority <= IRQ_UNLOCK_PRIORITY) {
	sign("\nunlock IRQs\n");
	irqUnlock(no);
	unlocked=1;
    }

    if (f & IRQ_ACTIVE){
      sign(" code=%x, data=%x",p->code,p->data);
      r=p->code(no,p->data);
    }
    f=f&IRQ_BLOCKMASK;
    if ((f==IRQ_MAYBLOCK && r)|| f==IRQ_BLOCK) {
      sign("blocking rest of interrupts\n");
      break;
    }
    if (f==IRQ_LEVELBLOCK) {
      int l=p->info.priority;
      irqHandler *prev;
      sign("blocking rest of this level");
      for (prev=p;p && p->info.priority==l;prev=p,p=p->next) {
	sign("priority %i @%x ",p->info.priority,p);
      }
      sign("done\n");
      p=prev;
    }
    sign("priority %i @%x ",p->info.priority,p);
  }
  if (!unlocked) {
    sign("\nlate unlock of IRQs\n");
    irqUnlock(no);
  }
  
  if (getSysGlocals()->thread && 
      getSysGlocals()->thread->dispatch)
    dispatchEmergencies(getSysGlocals()->thread->dispatch);
  

  interrupting--;
  leave();
}


extern char HexTable[16];

//---------------------------------------------------------------
/*! This function is called when an interrupt (exc-type) occurs.
 *  We then retrieve the list of handlers associated to that irq
 *  and then process each handler until we find a "Block" or the
 *  end of the queue.
 *  Note that the called handlers may choose to get the CPU STATE
 *  as first parameter (f&IRQ_EXCEPTION==IRQ_EXCEPTION) or to get
 *  only the number of that exception (f&IRQ_EXCEPTION==0).
 *///------------------------------------------------------------
void processExcList(excCpuState *state)
{
  irqHandler *p;

  if(SystemCrash) {
	SOS_print("KERNEL PANIC in SOS_crash");
	SOS_exit();
  }

  if (!getSysGlocals()) {
	SOS_print("KERNEL PANIC: No system Glocals\n");
	SOS_crash();
  }

  parano(1) {
    char number[2]=".";
    SOS_print("Exception occured<");
    number[0]=HexTable[state->number];
    SOS_print(number);
  }

  if (nestedexc>NESTED_EXCEPTIONS_THRESHOLD) {
	SOS_print("KERNEL PANIC: too much exceptions\n");
	//	asm volatile("hlt");
	SOS_crash();
  }
  nestedexc++;
  parano((irqListHead(exc(state->number)))!=backup_list[exc(state->number)]) {
    SOS_print("KERNEL PANIC : exceptions handlers modified without kernel permission!");
    log(KLOG_PANIC,0,"exception handler %i = %x (should be %x)",
	exc(state->number),irqListHead(exc(state->number)),
	backup_list[exc(state->number)]);
    //    asm volatile("hlt");
    SOS_crash();
  }

  for(p=irqListHead(exc(state->number));p;p=p->next) {
    int r=0;
    irqFlags f;

    parano(p) {
      if (p->pname) {
	kprint("handler@%x:%s",p,p->pname);
	kprint("(code = %x, info=%x)",p->code,p->info);
      }
      else kprint("unnamed handler @ %x",p);
    } //else kprint("<invalid handler %x>",p);


    f=p->info.flags;

    if (f & IRQ_ACTIVE) {
      parano(1) kprint(":called(%x,%x):",(int)state,p->data);

      if (f & IRQ_EXCEPTION)
	r=p->code((int)state,p->data);
      else
	r=p->code(state->number,p->data);
      parano(1) kprint("%i",r);
    }

    f=f&IRQ_BLOCKMASK;
    if ((f==IRQ_MAYBLOCK && r)|| f==IRQ_BLOCK)
      break;
    if (f==IRQ_LEVELBLOCK) {
      int l=p->info.priority;
      irqHandler *prev;
      for (prev=p;p && p->info.priority==l;prev=p,p=p->next);
      p=prev;
    }
  }
  parano(1) SOS_print(">Exception resolved--");

  nestedexc--;
}   


//-------------------------------------------------------------------
//! remove a handler from a list.
/*! has no effect if the given handler doesn't stand in the given
 *  list. doesn't free the memory associated to that handler.
 *///----------------------------------------------------------------
group "ksyms" {
  
void public irqRemoveHandler(int intno,irqHandler *toset)
{
  irqHandler **prev=NULL;
  irqHandler *curr;

  kSysLock(&irqLock);

  switch(intno) {
  case 0x0 ... 0xf:
    prev=excHandlers+intno;
    break;
  case 0x20 ... 0x2f:
    prev=irqHandlers+(intno-0x20);
    break;
  default:
    log(KLOG_WARNING,-1,"attempt to access an invalid interrupt");
    break;
  }

  for (curr=*prev; curr && curr!=toset ; curr=curr->next)
    prev=&(curr->next);
  
  if (curr)
    *prev=curr->next;

  kSysUnlock(&irqLock);
}

//! Install a handler in the list.
/*! Note that you'll have to get your memory zone for the handler first!
*/

void public  irqSetHandler(int intno, irqHandler *toset,
			   int (*code)(int,void*),void *data,
			   irqFlags flags, int priority)
{

  irqHandler **prev=NULL;
  irqHandler *curr;

  enter(DBINIT,"irq::setHandler");
  if(initLevel>INIT_STAGE1) {
    log(KLOG_LOG,0,"adding handler %x, code=%x, info=%x for irq %i",
	toset,code,flags,intno);
  }
  kSysLock(&irqLock);

  sign("checking intno (%2x): ",intno);
  switch(intno) {
  case 0x0 ... 0xf:
    sign("exception\n");
    prev=excHandlers+intno;
    break;
  case 0x20 ... 0x2f:
    sign("irq\n");
    prev=irqHandlers+(intno-0x20);
    irqCheckEnabled(intno-0x20);
    break;
  default:
    log(KLOG_WARNING,-1,"attempt to access an invalid interrupt");
    break;
  }

  sign("initializing handler structure\n");
  toset->code=code;
  toset->data=data;
  toset->info.flags=flags&(~IRQ_USER);
  toset->info.priority=priority;
  toset->info.tss=0;
  sign("+-----------------+-----------------+-----------------+-----------------+\n");
  sign("| code = %x | data = %x | flag = %x | pos  = %x |\n",
	toset->code,toset->data, toset->info,toset);
  sign("+-----------------+-----------------+-----------------+-----------------+\n");

  for (curr=*prev;curr && curr->info.priority>priority;curr=curr->next)
    prev=&(curr->next);

  toset->next=curr;
  *prev=toset;

  sign("prev=%x , *prev=%x\ntoset= %x , toset->next = %x\n",
	prev,*prev,toset,toset->next);
  kSysUnlock(&irqLock);
  //  anykey();
#ifdef __PARANOIA__
  backup_list[intno]=irqListHead(intno);
#endif  

  leave();
}



void public irqDumpState(excCpuState *st)
{
  dword cr0,cr2;
  kprintc(&logCon,"-\xc4\xc4\xc4- KERNEL PANIC -\xc4\xc4\xc4-\n");
  asm volatile("mov %%cr0,%0":"=r"(cr0));
  asm volatile("mov %%cr2,%0":"=r"(cr2));

  if (switching)
    kprintc(&logCon,"current switch level = %i\n",switching);

  kprintc(&logCon,"cs=%4x eip=%x eflags=%x\n",
	st->cs,st->eip,st->flags);
  kprintc(&logCon,"cr0=%x cr2=%x cr3=%x\n",cr0,cr2,pgGetDirectoryAddress());
  kprintc(&logCon,"ds=%4x  es=%4x  ss=%4x  fs=%4x  gs=%4x\n",
	st->ds,st->es,st->ss,st->fs,st->gs);
  kprintc(&logCon,"eax=%x  ebx=%x  ecx=%x  edx=%x\n",
	st->eax,st->ebx,st->ecx,st->edx);
  kprintc(&logCon,"esi=%x  edi=%x  esp=%x  ebp=%x\n",
	st->esi,st->edi,st->esp,st->ebp);
  kprintc(&logCon,"exception %2x   error code %x\n",
	st->number,st->errcode);
  kprintc(&logCon,"\xfa- -\xc4\xc4\xc4\xc4\xc4\xc4\xfa\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4-\xc4\xc4-\xfa\n");
}


/*!
 * set up a low-level (asm) handler for a given interrupt.
 * should not be called twice for the same number, nor be
 * called for IRQ/EXC handlers.
 * Further version will check you do not break those rulez.
 */

void public irqInstallHandler(int no, void (*hndlr)(), int dpl)
{
  dword offset=(dword)hndlr;
  IDT[no]=(struct ia32_gateDescriptor) {
    selector:KERNEL_CODE_SEG,
    type:IATYPE_INTGATE,
    dpl:dpl, present:1,
    offset_lo: offset%65536,
    offset_hi: offset/65536,
  };
  if (no >= 0x20 && no<0x30) irqCheckEnabled(no-0x20);
}

/*! irqInstallHandler is poorly suited for system call handler 
 *  and the like. Prefer "irqInstallTrap for them.
 */
void public irqInstallTrap(int no, void (*hndlr)(), int dpl)
{
  dword offset=(dword)hndlr;
  IDT[no]=(struct ia32_gateDescriptor) {
    selector:KERNEL_CODE_SEG,
    type:IATYPE_TRAPGATE,
    dpl:dpl, present:1,
    offset_lo: offset%65536,
    offset_hi: offset/65536,
  };
  log(KLOG_LOG,0,"new trap gate for int%x",no);
}

void public irqInstallTask(int no, word tss)
{
  IDT[no]=(struct ia32_gateDescriptor){
	selector:tss,
	type:IATYPE_TASKGATE,
	dpl:0,present:1
  };
  if (no >= 0x20 && no<0x30) irqCheckEnabled(no-0x20);
} 
}


//! default handler for any exception.
/*! this handler is set for low-level catch of any exception.
 *  if the exception is propagated until here (i.e. is not caught
 *  earlier by another handler), then we halt the system
 */
int irqDefaultHandler (int no, void *data)
{
	enter(DBMAIN,"irqDEfaultHandler");
	sign("EXC\n");
	sign("caught %2x",no);
	irqDumpState((excCpuState*)no);
	if ((((excCpuState*)no)->cs&3)==0)
	  logBackTrace(((excCpuState*)no)->ebp);

	fatal("unexpected interrupt");
	return intleave(SUCCESS); // just to make the compiler quiet.
}

int JumpToZeroHandler(int no, void *data)
{
  excCpuState *cpu=(excCpuState*)no;
  enter(DBMAIN,"irqJumpToZero");
  if (!cpu->eip) log(KLOG_PANIC,0,"trying to jump@null from %x",*(dword*)(cpu+1));
  cpu->eip = *(dword*)cpu->esp;
  irqDumpState(cpu);
  logBackTrace(cpu->ebp);
  fatal("call <null> encountered");
  return intleave(FAIL);
}

irqHandler irqJmpZero={
  pname: "jump to zero handler",
};

irqHandler irqExcDefaults={
  pname:"default EXC handler",irqDefaultHandler,NULL,
  {IRQ_ACTIVE|IRQ_BLOCK|IRQ_EXCEPTION,IRQ_PDEFAULT}
};



/**** modinit_h ****/
kStatus _irqProtectJumpZero()
{
  irqSetHandler(exc(CPU_INVALID_OPCODE),&irqJmpZero,
		JumpToZeroHandler, NULL,
		IRQ_ACTIVE|IRQ_BLOCK|IRQ_EXCEPTION,IRQ_PHIGH);
  return SUCCESS;
}




/**** modinit ****
      {"no call <null>",INIT_STAGE1|INIT_CORE,_irqProtectJumpZero},
*****************/


void irqSetDefaults ()
{
   int i;
   for (i=0;i<32;i++) {
     excHandlers[i]=&irqExcDefaults;
     parano(1) backup_list[i]=irqListHead(i);
   }
   maskedInterrupts[0]=inb(0x21);
   maskedInterrupts[1]=inb(0xa1);
}

//! hardware enable of an interrupt request line
/*! Modifies the 8259A mask register to authorize a new interrupt.
 *  Note that _no_ is an IRQ number, NOT the interrption number as
 *  in the API !!
 */
void irqCheckEnabled(int no)
{
  enter(DBINT|DBMISC,"irq::checkEnabled");
  if (no>=0 && no<=15) {
    int slave=no/8;
    int channel=no%8;
    
    if (maskedInterrupts[slave]&(1<<(channel))) {
      maskedInterrupts[slave]&=~(1<<(channel));
      log(KLOG_LOG,0,"unmasking irq %i (mask is now %2x)",no,
	  maskedInterrupts[slave]);
      sign("irq mask is now %x\n",maskedInterrupts[1]*256+maskedInterrupts[0]);

      if (slave) {
	irqCheckEnabled(2);
	outb(maskedInterrupts[1],0xa1);
      } else outb(maskedInterrupts[0],0x21);
    }
  }
  leave();
}
