/**** sysheap.c ****************************************************
 ** Defines and initialises the system heap                       **
 ** included by blocman.c                                         **
 **---------------------------------------------------------------**
 ** Initial Release : pype - 10.10.00                             **
 ** Last Change: pype - 20.10.00 : auto-init                      **
 **   pype - 19.03.02 - Adapted to C version of lostzone          **
 **   pype - 27.11.03 : porting to the new moclass framework.     **
 *******************************************************************/
#include <sys/sos.h>
#include <sys/display.h>

bmObject sysHeap;

bmObject *esysHeap;

/**** modinit ****
      {"system heap",INIT_STAGE1|INIT_MEM,sysHeapInit,sysHeapTest},
******************/

/**** modinit ****
      {"system heap extension",INIT_STAGE2|INIT_MEM,esysHeapInit,NULL},
*****************/


/**** modinit_h ****/
int esysHeapInit()
{
  /* initialisation parameters */
  bmInit init={
	base:Sptr.himembase,
	size:0x00400000-(dword)l2a(Sptr.himembase),
	bm:&sysHeap,
	/*KMEM_KERNEL|KMEM_ALIGNED|KMEM_KDS|KMEM_USER,*/
	import:&_kernelImports
  };
  enter(DBINIT,"esysHeap::init");

  sign("esys heap begins @%x and is #%x",init.base,init.size);
  esysHeap=bmCreate(&bmCoreClass,&init);
  if (!esysHeap) errlog(KLOG_ERROR,KERR_NOENT,"void memory object");

/*   sign("uhMO = %x\n",uhMO); */
/*   esysHeap=(bmObject*)uhMO->controller; */
  sign("o adding into kalloc system...\n");
  anykey();

  /** HINT :
   * KDS and USER flags are set only temporary, waiting effective memory
   * managers to be built for theses zones. Once effective managers are 
   * built, the flags are removed from esysHeap
   */
  kmRegister("esys heap",KMEM_KERNEL|KMEM_ALIGNED|KMEM_KDS|KMEM_USER,
	     init.base, init.size,
	     esysHeap,(kmem_allocFct*)_alnew,(kmem_freeFct*)_free);
  sign("done\n");
  anykey();
  return intleave(SUCCESS);
}

/**** modinit_h ****/
int sysHeapInit()
{
  enter(DBMEM,"sysHeap::init");

  sign("o aligning lomem on lzZone granularity\n");
  if (((dword)Sptr.lomembase)%sizeof(lzZone))
    Sptr.lomembase+=sizeof(lzZone)-(((dword)Sptr.lomembase)%sizeof(lzZone));
  if (((dword)Sptr.lomemtop)%sizeof(lzZone))
    Sptr.lomemtop-=((dword)Sptr.lomemtop)%sizeof(lzZone);

  sign("o initializing sysHeap memory object\n");
  /*  shMO.base=l2a(Sptr.lomembase);
      shMO.size=(dword)Sptr.lomemtop-(dword)Sptr.lomembase;
      shMO.alist=NULL;
      shMO.controller = &sysHeap;
      moAddObject(&bmClass,&shMO);
  */
  sysHeap=(bmObject) {
    _class:&bmCoreClass,
    lost:&lzSystem,
    base:l2a(Sptr.lomembase),
    size:(vaddr_t)Sptr.lomemtop - (vaddr_t)Sptr.lomembase,
    import:_kernelImports,
    up:NULL,
  };

    /*  sign("o initializing sysHeap controler...\n");
	sysHeap.lost=&lzSystem;
	sysHeap.import=_kernelImports;
	sysHeap.size=_size;
	sysHeap.new=_new;
	sysHeap.free=_free;
	sysHeap.mo=&shMO;
	sysHeap.up=NULL;
    */


  sign("o declaring [%x..%x] as free",Sptr.lomembase,Sptr.lomemtop);
  lzAdd(&lzSystem,Sptr.lomembase,Sptr.lomemtop-Sptr.lomembase);
  sign("done\n");


  sign("o adding into kalloc system...\n");
  kmRegister("system heap",KMEM_KERNEL,
	     Sptr.lomembase, Sptr.lomemtop-Sptr.lomembase,
	     &sysHeap,(kmem_allocFct*)_new,(kmem_freeFct*)_free);
  anykey();
  return intleave(SUCCESS);

}

typedef struct _cell {
	struct _cell *next;
} _cell;

/**** modinit_h ****/
int sysHeapTest()
{
#ifdef __TEST_COMPONENTS__
  _cell *list=NULL,*p;
  int ok;
  enter(DBMEM|DBMISC,"sysHeap::test");
  
  sign("allocating 64Ko zones");
  while (ok) {
    sign(".");
    anykey();
    p=kalloc(KMEM_KERNEL,65536);
    if (p) {
      p->next=list;
      list=p;
    } else ok=0;
    sign("(got %x)",p);
    anykey();
  }
  sign("done.\n");
  sign("releasing zones");
  while(list) {
    p=list;
    if (p) {
      sign("freeing %x",p);
      anykey();
      list=list->next;
      kfree(p);
      sign(".");
    }
  }
  sign("done.\n");
  anykey();
  leave();
#endif /* test_components */
}
