/* -- slang -- */
#include <api/kernel.api>
#include <sys/global.h>
#include <api/kpaging.api>
#include <sys/display.h>
#include <mem/pgareas.h>
#include <slang.h>

moClass cowtest={
  pname:"COW test module",
  super:&moRootClass,
};

moObject cowObject={
  _class:&cowtest
};

symbols
group("local")
     export("cowtest-vaddr") vaddr_t vaddr;
     export("cowtest-paddr") mmAddr_t paddr;
end
end

kStatus init() 
{
  dword cr0;
  pgAreaInfo *nfo=NULL;
  pgfList list={next:NULL};

  DbPid=kCurrentTask();
  enter(DBINIT,"syscow::init");

  if (!(nfo=pgaAlloc(NULL,PG_SIZE*2,NULL,&cowObject)))
    errlog(KLOG_ERROR,0,"cannot allocate vaddr for COW test ...");

  if ((list.from=mmAlloc(MM_PAGED))==MM_NOTFOUND)
    errlog(KLOG_ERROR,0,"cannot allocate paddr for COW test ...");
  
  list.to=list.from+1;

  if (!pgSetMap(pgaBase(nfo),pgaBase(nfo)+PG_SIZE,&list,PGMAP_COPYONWRITE))
    errlog(KLOG_ERROR,0,"failed to setup ordinary COW page ...");

  if ((list.from=mmAlloc(MM_PAGED))==MM_NOTFOUND)
    errlog(KLOG_ERROR,0,"cannot allocate paddr for COW test ...");
  
  list.to=list.from+1;
  

  if (!pgSetMap(pgaBase(nfo)+PG_SIZE,pgaBase(nfo)+2*PG_SIZE,&list,PGMAP_SYSCOPYONWRITE))
    errlog(KLOG_ERROR,0,"failed to setup system COW page ...");

  vaddr=pgaBase(nfo);
  paddr=list.from;

  skiplevel=-1;

  kprint("ready to activate copy-on-write support...\n");
  anykey();

  asm volatile("mov %%cr0,%0":"=r"(cr0));

  cr0|=0x10000; // toggle the CR0.wp flag...
  asm volatile("mov %0,%%cr0"::"r"(cr0));
  
  kprint("Copy-on-write support in kernel mode activated\n");
  

  kprint("writing to system COW: ");
  anykey();
  *(dword*)a2l(pgaBase(nfo)+PG_SIZE)=0xcafebabe;
  kprint("done\n");
  kprint("writing to user COW: ");
  anykey();
  *(dword*)a2l(pgaBase(nfo))=0xdeadbeef;
  kprint("done\n");
  

  return intleave(SUCCESS);
}
