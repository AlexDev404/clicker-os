@plugin "client.pl","driver.pl"

#include "vm86.h"
#include <drivers.h>
#include <policy.h>
#include <api/ioman.sym>
#include <mem/paging.h>
#include <mem/pgareas.h>
#include <mem/pglist.h>
#include <x86/descrtbl.h>

using "dev.display":modes as video;


@driver {
 bus:"pci";
 provide:"display","vesa2";
}

#define MK_FAR(_vbeFarPtr) a2l(_vbeFarPtr[0]+_vbeFarPtr[1]*16)
#define VBE_FAR(x) unsigned short x[2]

struct vbeInfoBlock {
  char signature[4];             // == "VESA"
  short version;                 // == 0x0300 for VBE 3.0
  VBE_FAR(oemString);            // isa vbeFarPtr
  unsigned char capabilities[4];
  VBE_FAR(modeList);
  short totalMemory;             // as # of 64KB blocks
};

typedef struct vbeDriver {
  ioDriver head;
  ioDeviceNfo *dev;
  struct vbeInfoBlock *vib;
} vbeDriver;

enum vbeModeAttributes {
  VBE_SUPPORTED=1,
  VBE_HASTTY=4,
  VBE_COLOR=8,
  VBE_GRAPHICS=16,
  VBE_VGA=32,
  VBE_A000=64,
  VBE_LINEAR=128,
  VBE_DOUBLESCAN=256,
  VBE_INTERLACED=512,
  VBE_TRIBUFFER=1024,
  VBE_STEREOSCOPIC=2048,
  VBE_DUALHEAD=4096,
};

struct vbeModeInfo {
  word attributes;
  byte winA,winB;
  word granularity;
  word winsize;
  word segmentA, segmentB;
  VBE_FAR(realFctPtr);
  word pitch; // bytes per scanline
  
  word Xres, Yres;
  byte Wchar, Ychar, planes, bpp, banks;
  byte memory_model, bank_size, image_pages;
  byte reserved0;
  
  byte red_mask, red_position;
  byte green_mask, green_position;
  byte blue_mask, blue_position;
  byte rsv_mask, rsv_position;
  byte directcolor_attributes;
  
  dword physbase;
  dword reserved1;
  short reserved2;
};


//! ask VBE for the controller info block. 
/*! if successful, the pointer towards this block is 
 *  returned.
 */
struct vbeInfoBlock* vbeGetCtrlInfo()
{
  X_REGS16 in,out;
  X_SREGS16 segs;
  vaddr_t buffer=DOS_alloc(512);// cf VBE core p 33
  struct vbeInfoBlock *vib=a2l(buffer);

  memcpy(vib->signature,"VBE2",4); // we want VBE3.0 information
  in.x.ax=0x4F00;
  in.x.di=buffer&0xf;
  segs.es=buffer>>4;
  sign("invoking BIOS service 0x10 for VBE controller infos ->%x\n",buffer);
  vm86_callBIOS(0x10,&in, &out, &segs);
  return out.x.ax==0x004f?vib:NULL;
}


struct vbeModeInfo* vbeGetModeInfo(short mode)
{
  X_REGS16 in,out;
  X_SREGS16 segs;
  vaddr_t buffer          =DOS_alloc(256);// cf VBE core p 38
  struct vbeModeInfo  *vmi=a2l(buffer);

  segs.es=buffer>>4;
  in.x.ax=0x4f01;
  in.x.cx=mode;
  in.x.di=buffer&0xf;

  vm86_callBIOS(0x10,&in, &out, &segs);

  /*  log(KLOG_LOG,0,"VBEmodeInfo returned %4x\n"
      "  %ix%i, %ibpp with %c%c%c%c\n"
      "  lfb @ %x",
      out.x.ax,vmi->Xres,vmi->Yres, vmi->bpp,
      vmi->attributes&1?'h':'-', // hardware support
      vmi->attributes&4?'t':'-', // tty support
      vmi->attributes&16?'g':'-',// graphic mode
      vmi->attributes&32?'l':'-',// linear framebuffer
      vmi->physbase
      );
  */
  return vmi;
}

/**
 *  This pointer remembers the location of the "policy info structure"
 *  of the service, which is necessary to add/delete instances.
 */
ioPolicyInfo *policy_ptr;

/**
 *  This pointer remembers the location of our own implementation
 *  structure, which is necessary to add/delete instaces.
 */
kdsImplement *server_ptr;

server "dev.display" {
  implements modes {

    method setMode (vbeDriver* vbe, message m) {
      X_REGS16 in, out;
      struct vbeModeInfo* vmi;

      static moClass fbClass={
	pname:"vbe framebuffer"
      };
      static moObject fbObject={
	_class:&fbClass,
      };

      enter(DBIO|DBINIT,"display:modes::setMode");
      in.x.ax=0x4f02;
      in.x.bx=m->mode;
      vmi=vbeGetModeInfo(m->mode);

      if (!(vmi->attributes&VBE_LINEAR)) {
	log(KLOG_WARNING,0,"switching to non-linear mode\n"
	    "  attr=%2x, bank=%iKB, screen=%iKB",
	    (unsigned)vmi->attributes, (unsigned)vmi->bank_size,
	    (vmi->pitch*vmi->Yres)/1024);
	sign("non-linear mode requested !?\n");
	skiplevel=-1;
	anykey();
      }

      if (vmi) {
	struct pgfList pf={
	  from: mm_abs2mm(vmi->physbase),
	  to:   mm_abs2mm(vmi->physbase+vbe->vib->totalMemory*65536),
	  next:NULL,
	};
	pgAreaInfo* pi=
	  pgaAlloc(NULL,vbe->vib->totalMemory*65536,
		   getSysGlocals()->thread->pnfo->userSpace,
		   &fbObject);
	pgSetMap(pgaBase(pi), pgaLimit(pi), &pf, PGMAP_READWRITE);

	{
	  word selector=segUser();
	  m->vram=pgaBase(pi)-segGetBase(selector);
	  log(KLOG_DEBUG,0,"frame buffer mapped at user address %x\n",
	      m->vram);
	}

	log(KLOG_DEBUG,0,"switching to mode %x",m->mode);
	sign("ready to switch to mode %x\n",in.x.bx);
	anykey();
	vm86_callBIOS(0x10,&in,&out,NULL);
	log(KLOG_DEBUG,0,"BIOS replied with %4x", out.x.ax);
	if (out.x.ax != 0x004f) return intleave(KERR_PARAM);
	/* we need to map phys... before we can do some painting there */
      }
      return intleave(KDSE_OK);
    }
  }

  on wakeup(kdsImplement *imp, ioPolicyInfo *pol) {
    policy_ptr=pol;
    server_ptr=imp;
  }
}

kStatus vbeAddDevice(ioDeviceNfo *dev)
{
  vbeDriver *d=(void *)kalloc(KMEM_KERNEL,sizeof(vbeDriver));
  
  enter(DBIO,"VBE::attachDevice");
  d->dev=dev;
  d->head.id=*(unsigned*)dev->data;
  sign("adding instance for vga#%i",d->head.id);

  if (!dev->config) {
    kdsNamer* devices=kdsLookup(NULL,"system.device",NULL).set;
    dev->config=kdsNamerNew(devices->dom,KDS_USRMANAGE,0);
  }
  if (!(d->vib=vbeGetCtrlInfo())) return FAIL;
  log(KLOG_DEBUG,0,"VBE::getCtrlInfo returned %x %s, %iKB VRAM avl.\n"
      "  oemString=%s",d->vib,
      d->vib->signature,d->vib->totalMemory*64,
      MK_FAR(d->vib->oemString));

  {
    word* modes=MK_FAR(d->vib->modeList);
    unsigned nbmodes,i;
    kdsNamer *cfgModes;

    for (nbmodes=0;modes[nbmodes]!=0xffff;nbmodes++);
  
    cfgModes=(kdsNamer*)
      kdsRegister(dev->config,"modes",KMKSET(0,0));
    sign("prepared room for %i video modes\n",nbmodes);

    for (i=0;i<nbmodes;i++) {
      char modename[]="?1234x1234x99-mem____";
      struct vbeModeInfo* vmi=vbeGetModeInfo(modes[i]);
      
      if (vmi) {
	static char* memmodel[]={
	  "txt","cga","her","pln","pck","xxx","col","yuv","inv"
	};
	kprints(modename,sizeof(modename),"%ix%ix%i-%s",
		vmi->Xres, vmi->Yres, vmi->bpp,
		memmodel[vmi->memory_model>7?8:vmi->memory_model]);

	sign("(registering mode %i(%x) as [%ac])",modes[i],vmi->attributes,strlen(modename),modename);
	anykey();

	if (!kdsRegister(cfgModes,modename,KDS_ATOMIC|KDSA_INT,
			 (kdsValue){i:(vmi->attributes&VBE_LINEAR)?
					(modes[i]|0x4000):modes[i]}))
	  log(KLOG_WARNING,0,"VBE mode %s already registered. %i ignored",
	      modename, (vmi->attributes&VBE_LINEAR)?(modes[i]|0x4000):modes[i]);

	kfree(vmi);
	kdsRegister(cfgModes,"current",KDS_ATOMIC|KDSA_INT,(kdsValue){i:3});
      }
    }
  }
  ioAddInstance(policy_ptr, (ioDriver*) d, server_ptr);
  
  return intleave(SUCCESS);
}

ioDriverControl driver={
  vbeAddDevice,
  NULL,
  NULL,
};



kStatus init() 
{
  //  skiplevel=-1;
  enter(DBINIT,"vbe.drv::init");
  vm86_prepare();
  
  sign("ready to use VBE BIOS interface\n");
  anykey();

  return intleave((kStatus) &driver);
}
