/* -- slang -- */
/*********************************************************************
 ** PAGERII enhances the default services of the microkernel pager: **
 **-----------------------------------------------------------------**
 ** - An enhanced "page fault" handler for zero page & copy on write**
 ** - A references counter for each physical page (up to 256 alias) **
 ** - A new interface for memory objects                            **
 **-----------------------------------------------------------------**
 ** Initial release : pype - 27.04.01 - extracted from microkernel  **
 ** Last debug : error status was not correctly forwarded in CLUSTER**
 *********************************************************************/
#define __MODULE__
#define __PAGER2__
#define __CLUSTER_C
//#define __NO_DEBUG__
#include <sys/global.h>

//#include <mem/paging.h>
#include <mem/memobj.h>
#include <sys/interrpt.h>
#include <mem/cellman.h>
#include <usemod.h>
#include <mem/pager2.h>
#include <api/paging.h>
#include <mem/ppos.h>
#include <slang.h>

/*! \defgroup modpager2 modules.pager2
 *  extensions to the microkernel-embedded paging system.
 *  \see kds://services.sys.paging
 */


//! local cells provider
/*! note that we need one in each address space, but it must be the
 *  very same. But we want a transparent access! aargh! how to do
 *  this ???
 *  Well, clicker introduced the concept of PPO (process private objects?)
 *  that forces a system object to be reallocated at the same address
 *  in each address space, but still residing on a separate physical page.
 *
 *  \see _cellProviderClone
 */
struct cmControl *kolistCellProvider=NULL;

symbols
group("services-var.sys.paging")
import("pgGetFrame") kdsProcPtr* pgGetFrame;
import("pgReleaseFrame") kdsProcPtr* pgReleaseFrame;
end
import("ksyms.seg.free") kdsProcPtr* segFree;
end

cmInit kolistCmInit={
  KMEM_USER,KMEM_USER,
  sizeof(koList),
  4096,
  16,
};


kStatus pgClusterRegion(pgCluster* me,dword base, dword size);
pgCluster *pgClusterNew(moClass *class);
void pgClusterKill(pgCluster *me);
dword pgClusterGet(pgCluster *c,int size);
void pgClusterFree(pgCluster *c, dword base, int size);
kStatus pgClusterSetMode(pgCluster *cl, int mode);

typedef kStatus (pporeg_fct)(struct ppoEntry *);
typedef void* (ppoalloc_fct)(int);
typedef moClass* (mocln_fct)(moClass*);

symbols group("ksyms")
     import("ppoAlloc") ppoalloc_fct *ppoAlloc;
     import("ppoRegister") pporeg_fct *ppoRegister;
     import("moCloneClass") mocln_fct *moCloneMemoryClass;
end
end


moClass *cmClass;

/*! function used when cloning the address space to keep a
 *  valid pointer into cellProvider. If you really got interrested
 *  by that kind of feature, give a look at the ppoAlloc function.
 *  NOTE that it mught lead to a cloning of the CELLMAN class too!
 */
void _cellProviderClone(struct ppoEntry *pe)
{
  void* x;
  moClass *cellMan;

  enter(DBMEM|DBMISC,"pager2::cellProviderClone");
  sign("allocating private memory...");
  x=ppoAlloc(sizeof(cmControl));
  sign("got %x\n",x);
  if (x!=pe->reference)
    log(KLOG_SEVERE,0,"Cannot recover correct address for cell provider\n"
	"got address %x instead of %x",x,pe->reference);
  else {
    moObject *it;
    sign("cloning CELLMAN memory class...");
    cellMan=moCloneMemoryClass(cmClass);
    sign("%x\n",cellMan);
    sign("creating a new cell controler\n");
    it=cmClass->new(cellMan,&kolistCmInit);
    if (it) {
      sign("copy controller to PPO memory...");
      memcpy(x,it->controller,sizeof(cmControl));
      sign("adjusting pointers...");
      kfree(it->controller);
      it->controller=x;
      sign("done\n");
    }
  }
  leave();
}


//! module initialisation. 
/*! We create the local cell provider and then calling every sub-module
 *  init function.
 */
kStatus init() 
{
  moObject *it;
  kStatus ok;
  int level;

  enter(DBINIT,"pager2::pager2");

  level=0;
  _init();
  level++;
  cmClass=moFindClass(((kid32){name:"CELL"}).id);
  if(cmClass && (it=cmClass->new(cmClass,&kolistCmInit))){
    sign("okay, got the memory object...\n");
    kolistCellProvider=(cmControl*)it->controller;
    log(KLOG_LOG,0,"kolist provider @ %x, new=%x",kolistCellProvider,
	kolistCellProvider->new);
  } else return intleave(FAIL);
  level++;
  kprint("initialising page frame viewer...");
  anykey();

  if (!(ok=pageFrameViewerInit())) goto out;
  level++;
  kprint("testing...");
  if (!(ok=pageFrameViewerTest())) goto out;
  level++;
  kprint("ok\ninitialising page frame counter...");
  if (!(ok=pgCountInit())) goto out;
  level++;
  kprint("ok\ninitialising address spaces support...");
  if (!(ok=spaceInit())) goto out;
  level++;
  kprint("ok\nallocating PPO memory for cells list...");
  anykey();
  {
    struct ppoEntry p={reference:NULL,temp:NULL,size:sizeof(cmControl),
		clone:_cellProviderClone};
    void *killme=kolistCellProvider;
    if (!(ok=ppoRegister(&p))) goto out;
    level++;
    sign("copying controller (%x -> %x , #%i)...",
	  kolistCellProvider,p.reference,sizeof(cmControl));
    memcpy(p.reference,kolistCellProvider,sizeof(cmControl));
    anykey();
    sign("adjusting pointers...\n");
    kolistCellProvider=p.reference;
    ((cmControl*)(p.reference))->mo->controller=p.reference;
    kfree(killme);

  }
  kdsRegister(NULL,"koLib.cellProvider",KPTR(kolistCellProvider));

  kprint("ok\n");
  anykey();

 out:
  if (!ok) log(KLOG_ERROR,0,"pager2 init failed at internal level %i",level);
  return intleave(ok);
}

server("pager II","sys.paging")
implements("cluster")
method("new") _pgClusterNew(void *s,register struct pgCNMsg *m)
{
  m->cluster=pgClusterNew(m->_class);
  return KDSE_OK;
}

method("kill") _pgClusterKill(void *s,register struct pgCNMsg *m)
{
  pgClusterKill(m->cluster);
  return KDSE_OK;

}

method("get") _pgClusterGet(void *s,register struct pgCGMsg *m)
{
  m->base=pgClusterGet(m->cluster,m->size);
  return KDSE_OK;

}

method("free") _pgClusterFree(void *s,register struct pgCGMsg *m)
{
  pgClusterFree(m->cluster,m->base,m->size);
  return KDSE_OK;
}

method("region") _pgClusterRegion(void *s,register struct pgCGMsg *m)
{
  if (pgClusterRegion(m->cluster,m->base,m->size))
  return KDSE_OK;
  else return KERR_PARAM;
}

method("setmode") _pgClusterSetMode(void *s,register struct pgCGMsg *m)
{
  if (pgClusterSetMode(m->cluster,m->size))
  return KDSE_OK;
  else return KERR_PARAM;
}

end // implements cluster
implements("frameViewer")
     method("map") pfvMap(void *,register struct pgFVMsg*);
     method("unmap") pfvUnmap(void *,register struct pgFVMsg*);
end
implements("spaces")
     method("new") spaceCtor(void *s,struct pgSNMsg);
     method("kill") spaceDtor(void *s,struct pgSKMsg);
     method("search") spaceSearch(void*s,struct pgASMsg);
end
end

client("sys.process","pidTable") pidClient;


service("sys.paging","default")
     interface("cluster",{"new","kill","get","free","region","setmode"});
     interface("frameViewer",{"map","unmap"});
     interface("spaces",{"new","kill","search"});
end
