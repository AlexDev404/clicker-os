/************************************************************
 ** Kommunikator Sharing System                            **
 ** ------------------------------------------------------ **
 ** Technically speaking, the sharing and storing area of  **
 ** a domain *are* memory objects. Note that it is impor-  **
 ** tant that the memory area used by stores&shares are    **
 ** actually *dedicated* to that use (rather than reusing  **
 ** a general-purpose allocator) so that we're sure we can **
 ** safely export (as read-only) data present there ...    **
 **--------------------------------------------------------**
 ** Initial release : not yet released.                    **
 ***********************************************************/

#include <mem/moclass.h>

moHandler kommHandler;
moCreate  kommCreate;
moDestroy kommDestroy;

//! Reference for Kommunikator memory objects.
/*! When creating a new KDS domain, a couple of new 'komm' objects should
 *  get created aswell: one for "remote" and one for "local" mapping...
 */
moClass kommCoreClass={
  pname:"komm",
  mode: MOCLASS_KERNEL,
  handler: kommHandler,
  create:  kommCreate,
  destroy: kommDestroy,
};

//! this is a kommObject, somehow..
typedef struct kommShare{
  moClass *_class;
   void* base; 
   void* limit;

  /** we need a properly set up and allocated "pgTable" for the
   *  remote area (to map stuff as we need). 
   *  Using the frameviewer here might not be a so good idea since
   *  we don't want to compete against other processes and that we
   *  probably will prefer to be able to cache some mappings that
   *  are frequently used ...
   */
  
  pgTable tbl;

} kommObject;

struct kommShared {
   references count;
   pages_t nbpages;
   unsigned offset;
   size_t size;
   mmAddr_t frames[0];
};

struct kommInit {
  mmPages_t size;
  moObject *pool;
};


#define KOMM_DEFAULT_SIZE 16

void kommDestroy(kommObject *me)
{
  mmAddr_t* frames;
  int i;

  enter(DBKDS|DBMEM,"komm::~komm");
  
  sign("o freeing pages...\n");
  anykey();
  pgLockMap();
  frames=pgGetMap(me->base,me->base+me->size,NULL);
  pgSetMap(me->base,me->base+me->size,NULL,PGMAP_UNMAPPED);
  pgUnlockMap();
  for (i=0;i<me->size/PG_SIZE;i++) {
    if (frames[i]!=MM_NOTFOUND) mmPage(frames[i],MM_FREE,MM_PAGED);
  }

  sign("o releasing addresses...\n");
  pgaRelease(NULL,pgaBase(me->area),pgaLimit(me->area),(moObject*)me,NULL);

  leave();
}

//! builds the KOMMunikator memory object. 
/*! we get an area of virtual memory, set it to auto-zero and create a
 *  pgzone allocator on top of it.
 */
moObject *kommCreate(moClass *_class, kommInit *params)
{
  kommObject *me=kalloc(KMEM_USER,sizeof(kommObject));
  pgAreaInfo *area=NULL;

  enter(DBMEM|DBKDS,"komm::komm");

  if (!me) goto fail;
  
  me->_class=_class;

  {
    mmPages_t size=params->size?:KOMM_DEFAULT_SIZE;
    
    sign("allocating %x pages (using %s@%x) ...",size,
	 params->pool?params->pool->_class->pname:"<null>",params->pool);
    anykey();
    area=pgaAlloc(NULL,size*PG_SIZE,params->pool,(moObject*)me);
    if (!area) goto fail;
    me->base=pgaBase(area);
    me->limit=pgaLimit(area);
  }

  pgSetMap(me->base,me->limit,NULL,PGMAP_AUTOZERO);

  me->tbl={
    idx:-1, free:PG_NIL, single: PG_NIL, 
    datas: pgCurrSpace()->directory+(PG_DIRIDX(me->base)*1024)+PG_TBLIDX(me->base)
  };
  
  pgFreeZone(&me->tbl,0,(me->limit-me->base)/PG_SIZE);

  return xleave(moObject*,me);
 fail:
  if (area) pgaRelease(NULL,pgaBase(area),pgaLimit(area),(moObject*)me,NULL);
  if (me) kfree(me);
}






//! ensures a pointer is exportable
/*! being exportable means the pointer is either in the domain's
 *  'store' or in the domain's "local" share
 */
static inline kommShare *_check(kdsDomain *dom, void *ptr, size_t len)
{

  if (ptr>dom->store->base && ptr+len<dom->store->limit)
    return dom->store;
  if (ptr>dom->local->base && ptr+len<dom->local->limit)
    return dom->local;
  return NULL;
}

/* ensure we have a copy of DAT:LEN in one of dom's exportable
 * area and then extract the list of pages where it is stored.
 * The pages extracted will be LOCKed as long as the alias stays
 */
kommShared* kommExport(kdsDomain *dom, void* dat, size_t len)
{

  kommShared *xp=NULL;
  
  enter(DBKDS|DBSTORE|DBSYNC,"komm::export");
  
  if (!_check(dom->local,dat,len)&&
      !_check(dom->store,dat,len)) {
    void* target=dom->local->alloc(len);
    
    sign("creating an exportable copy of %x at %x\n", dat,target);
     memcpy(target,dat,len);
     dat=target;
  }
  
  {
    vaddr_t from=l2a(target);
    vaddr_t to=l2a(target+len);
    pages_t nb=(PG_ALNUP(to)-PG_ALNDN(from))/PG_SIZE;
    
    sign("allocating a descriptor of %i frames for %x\n",nb,dat);
    
    xp=kalloc(KMEM_KERNEL,sizeof(struct kommShared)+nb*4);
    xp->nbpages = nb;
    xp->offset  = from % PG_SIZE;
    xp->size    = len;
    CREATED(xp);
    sign("extract & lock frames for %x .. %x\n",from, to);
    
    pgLockMap();

    /** note: we should keep a small counter for frames we're locking
     *  so that later "dismiss" can keep pages locked as long as there
     *  are multiple mapping of them ... and we have the 'frame counter'
     *  for that in PFV ..
     */
    
    pgGetMap(PG_ALNDN(from),PG_ALNUP(to),&xp->frames);
    pgSetMap(PG_ALNDN(from),PG_ALNUP(to),NULL,PGMAP_LOCKED);
    
    pgUnlockMap();
  }
  return xleave(kommShared *,xp);
}

/* find a place in dom's remote share to store the data 
 * described by 'ip' and map them there ...
 */
void* kommImport(kdsDomain *dom, kommShared *ip)
{
  vaddr_t mapping=pgGetZone(dom->remote,ip->nbpages);
  
  ATTACH(xp);
  if (mapping==INV_VADDR) return NULL;
  pgSetMap(NULL,mapping,mapping+PG_SIZE*ip->nbpages,ip->frames,
	   PGMAP_READONLY);
  
  return a2l(mapping)+ip->offset;
}


/* we're done in dom with the mapping of 'ip'. Let's release
 * that and return the mapping for later use ...
 */
void kommRelease(kdsDomain *dom, kommShared *ip, void* mapped)
{
  vaddr_t mapping=l2a(mapped-ip->offset);
  pgSetMap(NULL,mapping,mapping+PG_SIZE*ip->nbpages,NULL,PGMAP_UNMAP);
  pgFreeZone(dom->remote,mapping,ip->nbpages);
  DETACH(xp);
}

/* finally release an item. If the item was built in the "local" share, 
 * we delete the copy too ...
 */
void kommDismiss(kdsDomain *dom, kommShared *ip, void* initial)
{
  kdsShare *from=_check(dom,initial,ip->size);

  pgLockMap();
  
  pgSetMap(NULL,

  kfree(ip);
}
