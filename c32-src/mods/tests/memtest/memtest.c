/****************************************************
** Memory test module                              **
**-------------------------------------------------**
** Performs some test-operations on different      **
** Memory-Management components of the kernel.     **
** The allocated resources are not freed so that   **
** you can check the tests results.                **
** Such resources IDs will be logged.              **
**-------------------------------------------------**
** Initial release : pype - 27.03.01               **
** Last Change : pype - 27.03.01 : tests GDT.      **
*****************************************************/




#define __MODULE__
#include <sys/global.h>
#include <sys/showinfo.h>
#include <sys/kds.h>
#include <sys/display.h>
#define __MOD_USE_SEGMENTS__
#include <usemod.h>
#include <api/paging.h>
#include <x86/descrtbl.h>
#include <einstein.h>
#include <sys/error.h>

int init();


word createLdt(int nbentries)
{
  void *mem;
  word selector;
  enter(DBMEM,"memtest::createLdt");
  sign("kallocating memory (%x bytes)\n",nbentries*8);
  anykey();
  mem=kalloc(KMEM_USER,nbentries*8);
  sign("selecting selector...");
  anykey();
  if (selector=segSelect(0)) {
    sign(" got %x",selector);
    sign("creating GDT entry\n");
    anykey();
    segSetLdt(0,selector,l2a(mem),nbentries,NULL);
    sign("activating\n");
    anykey();
    memset(mem,0,nbentries*8);
    segTblInit((ia32_descriptor*)mem,nbentries);
    segUnlock(0,selector);
    sign("done\n");
  }
  anykey();
  leave();
  return selector;
}


char buffer[65536];
//-------------------------------------------------------------
//! Descriptors tables test. ("ksyms.seg.*")
/*! This will attempt to create some objects into a given
 *  descriptor table (a LDT created by createLdt or the GDT)
 *  it might log some errors if called with a LDT as arguments
 *  while it attempts to create objects (such TSS or LDT)
 *  that may only exist in GDT.
 *///----------------------------------------------------------
testTable(word ldt)
{
   word sel;
   enter(DBMEM,"memtset::testTable");
   seterrno(0);
   sel=segSelect(ldt);
   sign("setting selector %x in table %x:\n",sel,ldt);
   sign("65536 bytes data: ");
   anykey();
   if(segSetSegment(ldt,sel,l2a(buffer),65536,IATYPE_DATA|IATYPE_DPL3,
	IAFLAG_GRAN1B))
   sign("ok\n"); else sign("oops(%x)\n",errno);
   sel=segSelect(ldt);
   sign("setting selector %x in table %x:\n",sel,ldt);
   sign("16*4K data: ");
   anykey();
   if(segSetSegment(ldt,sel,l2a(buffer),65536,IATYPE_DATA,
	IAFLAG_GRAN4K|IAFLAG_BIG))
   sign("ok\n"); else sign("oops(%x)\n",errno);
   sel=segSelect(ldt);
   sign("setting selector %x in table %x:\n",sel,ldt);
   sign("8192 entries LDT: ");
   anykey();
   if(segSetLdt(ldt,sel,l2a(buffer),8192,NULL))
   sign("ok\n"); else sign("oops(%x)\n",errno);
   sel=segSelect(ldt);
   sign("setting selector %x in table %x:\n",sel,ldt);
   sign("64K TSS: ");
   anykey();
   if(segSet(ldt,sel,IATYPE_TSS,l2a(buffer),65536,IAFLAG_GRAN1B))
   sign("ok\n"); else sign("oops(%x)\n",errno);
   sel=segSelect(ldt);
   sign("setting selector %x in table %x:\n",sel,ldt);
   sign("task gate: ");
   anykey();
   if(segSetTaskGate(ldt,sel,0x38,2))
   sign("ok\n"); else sign("oops(%x)\n",errno);
   sel=segSelect(ldt);
   sign("setting selector %x in table %x:\n",sel,ldt);
   sign("call gate: ");
   anykey();
   if(segSetCallGate(ldt,sel,0x08,2,init))
   sign("ok\n"); else sign("oops(%x)\n",errno);
   leave();
}

//! basic paging test "services.sys.paging:table"
/*! This mostly test the allocation service & page table
 *  creation. If successful, the page table should holds
 *  only "0" entries, except for the very first page that
 *  is marked "P"
 */
testPg1()
{
  int t;
  pgTable pt;
  enter(DBMISC,"memtest::testPaging1");
  sign("creating a new table in pgSpace %x\n",pgCurrSpace());
  t=pgNewTable(pgCurrSpace(),NULL);
  log(KLOG_LOG,0,"testPaging1 got page table %3x",t);
  sign("mapping table %x... ",t);
  if (pgMapTable(pgCurrSpace(),t,&pt)) {
    int i,p;
    sign("ok\n");
    sign("allocate test\n");
    anykey();
    for (i=PG_TBL_ENTRIES/2;i;i=i>>1) {
      sign("%x pages :",i);
      p=pgGetZone(&pt,i);
      sign("@ %x | ",p);
      sign("pt = {free:%x,single:%x}\n",pt.free,pt.single);
      anykey();
    }
    pgUnmapTable(&pt);
  }
  leave();
}

//! deeper pager testing
/*! this test fully checks the zone allocation/delocation and
 *  the zone-merge system. If succesful, you should have a 65
 *  pages zone followed by a "0" page and one huge zone with
 *  the rest of the page table.
 */
testPg2()
{
  int t;
  pgTable pt;
  enter(DBMISC,"memtest::testPaging2");
  sign("creating a new table in pgSpace %x\n",pgCurrSpace());
  t=pgNewTable(pgCurrSpace(),NULL);
  log(KLOG_LOG,0,"testPaging2 got page table %3x",t);
  sign("mapping table %x... ",t);
  if (pgMapTable(pgCurrSpace(),t,&pt)) {
    int i,p;
    sign("mapped by %x",&pt);
    sign("full-alloc...");
    anykey();
    if (pgGetZone(&pt,PG_TBL_ENTRIES)==0) {
      sign("pt = {free:%x,single:%x}\n",pt.free,pt.single);
      sign("ok\n free wave: 64");
      anykey();
      for (i=0;i<PG_TBL_ENTRIES;i+=128) {
	sign("(%i)",i);
	pgFreeZone(&pt,i,64);
	sign("pt = {free:%x,single:%x}\n",pt.free,pt.single);
	anykey();
      }
      sign("done\n free single pages");
      anykey();
      for (i=64;i<128;i+=2) {
	sign("(%i)",i);
	pgFreeZone(&pt,i,1);
	sign("pt = {free:%x,single:%x}\n",pt.free,pt.single);
	anykey();
      }
      sign("done\n force some merge...");
      for (i=128+64;i<PG_TBL_ENTRIES;i+=128) {
	sign("(%i)",i);
	pgFreeZone(&pt,i,64);
	sign("pt = {free:%x,single:%x}\n",pt.free,pt.single);
	anykey();
      }
      for (i=67;i<128;i+=2) {
	sign("(%i)",i);
	pgFreeZone(&pt,i,1);
	sign("pt = {free:%x,single:%x}\n",pt.free,pt.single);
	anykey();
      }

      sign("done!\n hope i forgot nobody ;)\n");
    }
    pgUnmapTable(&pt);
  }
  leave();
}


//! Enhanced pager tests.
/*! this test checks the blocman interface (pages take/give)
 *  and the auto-zero mechanism. You will get a lot of "Page
 *  Faults" during the process, but none should stop the
 *  kernel or generate a "Kernel Panic".
 */
testPg3()
{
  int t;
  pgTable pt;

  enter(DBMISC,"memtest::blocman interface test");
  sign("creating a new table in pgSpace %x\n",pgCurrSpace());
  t=pgNewTable(pgCurrSpace(),NULL);
  log(KLOG_LOG,0,"testPaging3 got page table %3x",t);
  sign("mapping table %x... ",t);
  if (pgMapTable(pgCurrSpace(),t,&pt)) {
    int i,p;
    sign("mapped by %x",&pt);
    sign("full-alloc...");
    anykey();
    if (pgGetZone(&pt,PG_TBL_ENTRIES)==0) {
      sign("checking");
      for (i=0;i<32;i++) {
	sign("(%i)",i);
	pgCheck((void*)((pt.idx<<22)+(i<<12)));
      }
      sign("done\n"); anykey();
      log(KLOG_LOG,0,"take test");
      sign("taking");
      for (i=32;i<PG_TBL_ENTRIES;i+=32) {
	sign("(%i)",i);
	pgTake((void*)((pt.idx<<22)+(i<<12)),32,0);
      }
      sign("done\n"); anykey();
      log(KLOG_LOG,0,"read test");
      sign("testing");
      {
	char *test=(char*)(a2l((void*)(pt.idx<<22)));
	for (i=0;i<PG_TBL_ENTRIES;i++) {
	  sign(".");
	  sign("%x:%i",test,*test);
	  test+=4096;
	}
      }
      sign("done\n"); anykey();
      log(KLOG_LOG,0,"give test");
      sign("giving");
      for (i=0;i<PG_TBL_ENTRIES;i+=32) {
	sign("(%i)",i);
	pgGive((void*)(pt.idx<<22)+(i<<12),32,0);
      }
      sign("done\n"); anykey();
      log(KLOG_LOG,0,"auto-zero test");
      sign("auto-zero testing...");
      {
	char *test=(char*)(a2l((void*)(pt.idx<<22)));
	for (i=0;i<PG_TBL_ENTRIES;i++) {
	  sign(".");
	  sign("%x:%i",test,*test);
	  test+=4096;
	}
      }
      log(KLOG_LOG,0,"all test done and successful");
      sign("done\n"); anykey();
    }
    pgUnmapTable(&pt);
  }
  leave();
}


init() 
{
  word t1,t2;
  int i;
  enter(DBMISC,"memtest::init");
  if (!segGetType || !segGetBase || !segGetSize || !segSet ||
      !segSelect || !segFree || !segLock || !segUnlock)
    log(KLOG_SEVERE,KERR_NOENT,"memtest - Required links missing ...");
  sign("creating tables... ");
  anykey();
  t1=createLdt(256);
  sign("256 entries in %x, ",t1);
  anykey();
  t2=createLdt(512);
  sign("512 entries in %x\n",t2);
  anykey();
  sign("using tables");
  testTable(t1);
  testTable(0);
  sign("Pager Test...\n");
  testPg1();
  testPg2();
  anykey();
  testPg3();
  sign("all test performed\n");
  anykey();
  leave();
}

