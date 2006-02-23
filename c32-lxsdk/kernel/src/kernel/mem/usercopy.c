/*******************************************************
 ** Give kernel access to User addresses, with proper **
 ** protection tests, etc.                            **
 **---------------------------------------------------**
 ** Initial release : pype - 16.03.02                 **
 *******************************************************/
@plugin "symbols.pl","error.pl"

#include <sys/global.h>
#include <sys/kalloc.h>
#include <x86/descrtbl.h>
//#include <einstein.h>

#define CACHE_ENTRIES 4

//! Internal function.
/*! used to look for a given selector in the thread's selector caches.
 *  If no cache exist, we create a new one.
 *  If entry is found, it is moved back at the top of the cache.
 * \return -1 if no match found.
 */
static dword _checkCache(word selector) {
  struct userResolver *cache=getSysGlocals()->userSegments;
  int i;
  struct userResolver temp;
  enter(DBSUB|DBSTORE,"usercopy::checkCache");
  if (!cache) {
    sign("creating a cache");
    cache=kalloc(KMEM_USER, sizeof(struct userResolver)*CACHE_ENTRIES);
    getSysGlocals()->userSegments=cache;
    memset(cache,0,sizeof(struct userResolver)*CACHE_ENTRIES);
  }

  for (i=0;i<CACHE_ENTRIES;i++)
    if (cache[i].selector==selector) {
      sign("found at %i",i);
      if (i!=0) {
	int j;
	temp=cache[i];
	for (j=i;j>0;j--) cache[j]=cache[j-1];
	cache[0]=temp;
      }
      return intleave(cache[0].USSoffset);
    }
      
  return intleave(-1);
  
}

//! internal function
/*! stores a resolved entry in the cache.
 *  new entries always go at head of the list. The list is maintained
 *  with a "least recently used" policy.
 */
static dword _putCache(word selector,dword USSoffset)
{
  struct userResolver *cache=getSysGlocals()->userSegments;
  int i,j;
  struct userResolver temp;
  
  enter(DBSUB|DBSTORE,"usercopy::checkCache");
  if (!cache) {
    sign("creating a cache... ");
    cache=kalloc(KMEM_USER, sizeof(struct userResolver)*CACHE_ENTRIES);
    getSysGlocals()->userSegments=cache;
    memset(cache,0,sizeof(struct userResolver)*CACHE_ENTRIES);
  }

  for (j=CACHE_ENTRIES-1;j>0;j--) cache[j]=cache[j-1];
  sign("storing...");
  cache[0]=(struct userResolver){selector:selector, USSoffset:USSoffset};
  
  leave();
}

group "ksyms" {
  
//! translates a user-space address in to a kernel-space address.
/*! it also checks that the selector is a DATA selector, that it has
 *  the writable property if needed and that bytes between target and
 *  target+size-1 will all fit within the segment limits.
 *  \ingroup nativeproc
 */
void* public userAddress(word selector, dword target, int size, int writable)
{
  dword offset,l;
  struct ia32_segDescriptor *d;

  enter(DBSUB|DBSTORE,"usercopy::getUserOffset");

  if (!selector) selector=segUser();
  d=(struct ia32_segDescriptor*)_segGet(selector, 0);
  offset=_checkCache(selector);
  if (offset==-1) {

    if (!d)
	errlog(KLOG_SECURITY,KERR_DENIED,"no descriptor found for user datas");
    if (!iaSeg_isData((ia32_descriptor*)d) || (d->type&IADATA_RW)<writable)
	errlog(KLOG_SECURITY,KERR_DENIED,"attemp to make kernel read a non-data segment");
    if (d->dpl!=3)
      errlog(KLOG_SECURITY,KERR_DENIED,"privilege error in kernel access to user datas");
    offset=(segGetBase(selector)-l2a(NULL));
    _putCache(selector,offset);
  }
  
  l=_segLimit(selector);
  if ((d->type&IADATA_EXPDOWN)==IADATA_EXPUP && (target>=l || size> l-target))
    errlog(KLOG_SECURITY,KERR_PARAM,
	   "access range out of segment bounds %4x:%x..%x (EUP limit=%x)",
	   selector, target, target+size-1, l);
  if ((d->type&IADATA_EXPDOWN)==IADATA_EXPDOWN && 
      (target<l || (target-1+size)<0xffffffff))
    errlog(KLOG_SECURITY,KERR_PARAM,
	   "access range out of segment bounds %4x:%x..%x (EUP limit=%x)",
	   selector, target, target+size-1, l);
  sign("translated to %x\n",offset+target);
  
  
  return xleave((void*) offset+target);

}

//! just compute a return address for user mode
/*! no bounds checking, no selector checking, no cache insertion
 */ 
 void public toUser(word selector, vaddr_t logical)
   {
     vaddr_t offset;
     enter(DBSCALL,"a2u");
     if (!selector) selector=segUser();
     offset=_checkCache(selector);
     if (offset==-1) offset=(segGetBase(selector)-l2a(NULL));
     sign("selector base = %x",offset);
     sign("translating %x -> %4x:%x",logical, selector, logical - offset);
     return intleave(logical - offset);
   }
}
