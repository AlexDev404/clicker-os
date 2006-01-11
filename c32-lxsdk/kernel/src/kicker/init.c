/***** init.c ******************************************************
 ** System initialisation and startup tests.                      **
 **---------------------------------------------------------------**
 ** After low-level inits (by SOS and core _prepare), kernel will **
 ** run KINIT and start initializing every "internal" modules.    **
 **---------------------------------------------------------------**
 ** Initial release: Pype - 30.09.00                              **
 ** Last Debug     : none                                         **
 ** Last Changes   : Pype - 10.10.00 - systemheap initializing    **
 **       Pype - xx.03.01 - use System Log instead of ERROR       **
 *******************************************************************/
#define __DEBUG__
#define __KERNEL_PRESENT__
#define __SYNCHRONIZED_EXIT__
//#define __INTERACTIVE_INIT__
#include <sys/global.h>
#include <sys/showinfo.h>
#include <mem/lostzone.h>
#include <sys/sos.h>
#include <sys/error.h>
#include <glocals.h>
#include <sys/kds.h>
#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
#include <api/kthread.api>


/* the parameters used to fill the 'configuration' table
 * of SOS (e.g. operating constraints we require for proper operations)
 */
unsigned kinit_LoMemory=0x00020000;
unsigned kinit_HiMemory=0x00200000;
unsigned kinit_idtSize=0x40;
unsigned kinit_gdtSize=0x60;



#ifdef __KERNEL_PRESENT__

extern kInitSlot modinitTab[];
extern char* DbNam[];
extern int skiplevel;
extern char dsp_buffer[];
#include <x86/descrtbl.h>
ia32TblReg gdtr;

#include <mem/memmap.h>

extern struct mmRegion mmBiosRegion, mmKernelRegion, mmKextRegion, mmRomRegion;
void *diskimage_base, *diskimage_end;


void __end_bss(void);
void __start_system(void);
void __start_image(void);

struct mmPatch mmPatchList[]=  {
  {
    &mmBiosRegion,  
    0, MMSOS_LOMEMBASE,
    MMINIT_DEREFLIMIT,
  },
  {
    &mmKernelRegion,
    MMSOS_LOMEMBASE,
    0x000A0000,
    MMINIT_DEREFBASE,
  },
  {
    &mmKextRegion,
    //    __start_image,
    (unsigned) __start_image,
    0x00400000,
    //    __start_system,
  },
  {
    &mmRomRegion,
    0x000a0000,
    0x00100000,
  },
  {
    NULL,
    (unsigned) __end_bss,
    0x00400000,
    //__start_system,
  },
};

#else

kInitSlot modinitTab[1];
unsigned toswitch;
unsigned char dsp_buffer[256];
kThread sysThread;

void irqSetDefaults() {
  /* some code */
}

#endif


#ifdef __SYNCHRONIZED_EXIT__
#include <koLib/share.h>
kSemaphore exitRequest=ksemInit(0);
#endif


//! find the lowest level that is above THR
static int _minLevel(int thr)
{
  int i,l=INIT_AFTER;
  for (i=0;modinitTab[i].modname;i++) {
    if ((l > modinitTab[i].priority) && (modinitTab[i].priority>thr))
      l=modinitTab[i].priority;
  }
  return l;
}

/**
 * makes sure there is a sysglocal->thread as soon as the system starts,
 * so that items that try to read the current thread id from it can still
 * do their job when "no null ptr" is activated :)
 */
extern struct kThread sysThread;
struct sysGlocals systemGlocals={thread:&sysThread};

struct {
  struct kGlocals glocs;
  dword tag;
} kernelGlocals={glocs:(struct kGlocals){__errno:0}};

void* kinit_dsp_buffer()
{
  return &(systemGlocals.dsp_buffer);
}

void* kinit_glocal_tag()
{
  return &(kernelGlocals.tag);
}

int initLevel=0;

struct mubo_mod {
  unsigned start, end, name, pad;
};

struct mubo_map {
  unsigned size, baselo, basehi, limitlo, limithi, status;
};

struct mubo_header {
  unsigned flags, lomm, himm, bdrv, cmd, modcnt;
  struct mubo_mod *modaddr;
  unsigned syms[4];
  unsigned mapcnt;
  struct mubo_map *mapaddr;
  unsigned drvcnt, drvaddr, cfg, boot, apm, vbe[4];
};


extern struct mubo_header* multiboot_struct;
extern unsigned multiboot_magic;

//! Internal modules initialisation
/*! Modules below stage 1 are processed in a special loop while we
 *  havent any display component yet.
 */
void kinit()
{
  int stage=1;
  int i;

  struct kAction kernel_init;

  Sptr.medmembase=__end_bss;

  if (multiboot_magic==0x2badb002) {
    struct mubo_mod* mod=multiboot_struct->modaddr;
    struct mubo_map* map=multiboot_struct->mapaddr;
    unsigned n;
    SOS_print("multiboot information detected\n");
    diskimage_base=a2l(mod->start);
    diskimage_end=a2l(mod->end);
    for (n=multiboot_struct->modcnt;n;n--,mod++) {
      if (mod->start>=l2a(Sptr.himembase))
	Sptr.himembase=a2l(mod->end);
    }
    for (n=multiboot_struct->mapcnt;n;n-=sizeof(*map),map++) {
      if (map->limithi==0 && map->basehi==0 && map->limitlo>l2a(Sptr.maxhimem))
	Sptr.maxhimem=a2l(map->limitlo+map->baselo);
    }
  }


  if (getSysGlocals()!=&systemGlocals) {
    SOS_print(KERROR "invalid glocals pointer");
    SOS_exit();
  }

  (getSysGlocals()->dsp_buffer)=dsp_buffer;
  (getSysGlocals()->dsp_ptr)=1;

  if (initLevel) {
    SOS_print(KERROR "recursive call to kinit!");
    SOS_exit();
  }

  SOS_print("\n--- kernel initialization ---\n[");

  while (initLevel<INIT_STAGE1) {

     
     for (i=0;modinitTab[i].modname;i++) {
      if (modinitTab[i].priority==initLevel && modinitTab[i].init) {
	if (!modinitTab[i].init(initLevel)) {
	  SOS_print(KERROR "early failure\n");
	  SOS_exit();
	} 
      }
	
	
    }
    initLevel=_minLevel(initLevel);
  }
#ifdef __KERNEL_PRESENT__
  // WARNING: do NOT use kprint or any of its childs  (log, enter ...)
  // before this point is met.


  DbMsk=~(DBINT|DBMEM|DBNFO|DBSTORE|DBSYNC|DBKDS|DBALLOC|DBPAGING);
  
  DbNam[0]="<TOP LEVEL>";
  getSysGlocals()->_DbTop=0;

  enter (DBMAIN,"kInit");
  kprint("Initialisation stage 0 %Creached%C\n",
	CON_COLOR(WHITE,BLACK),CON_COLOR(LGREY,BLACK));
  kprint("use SHIFT+F1 .. SHIFT+F4 to switch consoles\n");
#ifdef __PARANOIA__
  kprint("kernel in paranoia mode. extensive useless tests running\n");
#endif
  asm volatile("sgdt %0"::"m"(gdtr));
  kprint("GDTR: limit = %4x - base %x \n",gdtr.limit,gdtr.base);

#ifdef __DEBUG__
#ifdef __INTERACTIVE_INIT__
  kprint("kernel in debug-mode(%x) press [SHIFT+SPACE] to bypass anykey()\n",
	 DbMsk);  
  skiplevel=-1;
  anykey();
#else
  skiplevel=0;
#endif
#endif
  stage=0;



  while (initLevel<INIT_AFTER) {
    for (i=0;modinitTab[i].modname;i++) {
      if (modinitTab[i].priority==initLevel && modinitTab[i].init) {
	kSetAction(&kernel_init,"system initialization");
	kprint ("o %s ...",modinitTab[i].modname);
	anykey();
	if (!modinitTab[i].init(initLevel)) {
	  kprint(KERROR "modinit failure (%i)",errno);
	  anykey();
	  error("modinit failure");
	}
#ifdef __PARANOIA__
	if (getSysGlocals()->_DbTop!=1) {
	  kprint(KERROR "unbalanced enter/leave\n");
	  fatal("bad init: unbalanced enter/leave");
	}
#endif
	if (modinitTab[i].check) {
	  kprint(" testing ...");
	  if (!modinitTab[i].check()) {
	    kprint(KERROR "modtest failure (%i)",errno);
	    anykey();
	    error("modtest failure");
	  }
	}
#ifdef __PARANOIA__
	if (getSysGlocals()->_DbTop!=1) {
	  kprint(KERROR "unbalanced enter/leave\n");
	  fatal("bad init: unbalanced enter/leave");
	}
#endif
	kCompleteAction();
	kprint("%Cdone%C.\n",CON_COLOR(LGREEN,BLACK),CON_COLOR(LGREY,BLACK));
      }
    }
    

    //    paranoia_init_check();

    initLevel=_minLevel(initLevel);
    if ((initLevel&INIT_STAGEMASK)!=(stage<<4)){
       stage=initLevel>>4;
       kprint("Initialisation stage %i %Creached%C\n",stage,
	      CON_COLOR(WHITE,BLACK),CON_COLOR(LGREY,BLACK));
       log(KLOG_LOG,0,"Initialisation stage %i %Creached%C",stage,
	      CON_COLOR(WHITE,BLACK),CON_COLOR(LGREY,BLACK));
#ifdef __INTERACTIVE_INIT__
       skiplevel=-1;
#endif

    }
  }

  kprint("\nSystem Initialisation %Ccomplete%C\n",
		CON_COLOR(LCEYLAN,BLACK),CON_COLOR(LGREY,BLACK));
  log(KLOG_LOG,0,"System Initialisation %Ccomplete%C",
		CON_COLOR(LCEYLAN,BLACK),CON_COLOR(LGREY,BLACK));
  sign("ok.\n");


#ifdef __SYNCHRONIZED_EXIT__
  kprint("--\n"
	 "system ready. You may move to control panels with %C[SHIFT+F4]%C\n", 
	 CON_COLOR(WHITE,BLACK), CON_COLOR(LGREY,BLACK));
#ifdef __INTERACTIVE_INIT__
  kprint("press %C[ESC]%C now to close initialization thread\n\n",
	 CON_COLOR(WHITE,BLACK), CON_COLOR(LGREY,BLACK));
  while(!dspTestKey(1)) {
  }
#endif
  //  threadSuspend();
  ksemWait(&exitRequest);
  SOS_exit();
#endif
  leave();
#endif
}

#ifdef __KERNEL_PRESENT__
//! do whatever you wish before the kernel exits.
void kreset() {
  enter(DBMAIN,"kReset");
  log(KLOG_LOG,0,"system is about to halt now");

  // include code to halt all services.
  
  ksemSignal(&exitRequest);
  threadResched();
  leave();
}
#endif
