/* -- slang -- */
/**
 * A stupid test module that shows "hello world" on screen
 */
#include <api/kernel.api>
#include <sys/global.h>
#include <x86/descrtbl.h>
#include <slang.h>

#include "bios32.h"

struct Bios32Header *bios32;



ia32Selector Bios32Lookup(dword service)
{
  dword result, cseg_size, offset, base_addr;

  log(KLOG_LOG,0,"function @%x, lookup %x : calling BIOS32 entry point (@%x)",
      Bios32Lookup,service,a2l(bios32->entry));

  anykey();
  
  asm volatile("cli;movl %4,%%edi; pushl %%cs; call %%edi;sti":
	       "=a"(result),"=c"(cseg_size), "=d"(offset),"=b"(base_addr):
	       "g"(a2l(bios32->entry)),"0"(service),"b"(0));

  switch(result&0xff) {
  case 0:
    log(KLOG_LOG,0,"BIOS32 service %x successfully located at %x(#%x)+%x",
	service, base_addr, cseg_size, offset);
    break;
  case 0x80:
    log(KLOG_ERROR,KERR_HARDWARE,"BIOS32: unknown service %x", service);
    break;
  default:
    log(KLOG_ERROR,KERR_HARDWARE,"BIOS32: unknown code %x querying service %x",
	result,service);
  }
  return (ia32Selector){};
}



kStatus init() { 
  dword *scan=a2l(0xE0000);
  char *check, sum;


  enter(DBINIT,"BIOS32 service lookup");

  sign("scanning");
  for (;scan<(dword*)a2l(0x100000) && *scan!=BIOS32_MAGIC;scan+=4) sign(".");
  sign("done\n");
  
  if (*scan!=BIOS32_MAGIC) errlog(KLOG_ERROR,0,"cannot find BIOS32 header");
  bios32=(struct Bios32Header*)scan;


  if (bios32->version!=BIOS32_CURRVERSION) 
    errlog(KLOG_ERROR,0,"invalid BIOS32 version (%i, should be %i)",
	   bios32->version, BIOS32_CURRVERSION);

  for (check=(char*)scan,sum=0;check<((char*)scan)+bios32->length*16;check++)
    sum+=*check;
  
  if (sum) errlog(KLOG_ERROR,0,"invalid checksum for BIOS32@%x",scan);

  log(KLOG_LOG,0,"BIOS32 found@%x [%x %x %x %x]",scan,*scan,*(scan+1),
      *(scan+2), *(scan+3));
  sign("asking for '%x' in BIOS service directory",BIOSPCI_MAGIC);

  Bios32Lookup(BIOSPCI_MAGIC);


  return intleave(SUCCESS);
}

service("hello","default")
     interface("default",{"hello","bye"});
end

