/**********************************************************
 ** abstracts the instance set management by policies    **
 **------------------------------------------------------**
 ** Possible options are:                                **
 ** [1]: having an AVL set.                              **
 ** [2]: having an AVL set plus a cache of N entries.    **
 ** [3]: having a table (krefAuth might be fine :)       **
 **------------------------------------------------------**
 ** __PS_*                                         **
 ** -DECL : the structure fields for the set.            **
 ** -ADD  : the operation of adding a ioPolicyEntry      **
 ** -CHECK: the operation of testing an entry in the set **
 ** -DEL  : the operation of removing an entry.          **
 ** -INIT : filling the -DECL fields                     **
 ** -INITCHECK : sanity check after -INIT is run         **
 ** -LOOKUP : search the set for a given id.             **
 **********************************************************/

#ifdef __DEV_POLICY_KREFAUTH

#endif



#ifdef __DEV_POLICY_CACHED_AVL
#ifdef __DECLARATIONS
#include <koLib/setavl.h>

#define POLICY_CACHE_SIZE 4
#define DBIOSTORE DBIO

struct ioPolicyEntry {
   avlNode *pointers;
   ioDevID id;
   kdsImplement *imp;
   ioDriver *drv;
};

#define __PS_DECL\
   avlTree *tree;\
   struct ioPolicyEntry *cache[POLICY_CACHE_SIZE]

#define __PS_ADD(policy, pointer) avlAdd(policy->tree, pointer, NULL)
#define __PS_CHECK(policy, instance) avlFind(pol->tree,&(instance->id))
#define __PS_DEL(policy, instance) avlDel(pol->tree, &(instance->id))
#define __PS_INIT(policy)\
   policy->tree=avlCtor(sizeof(struct ioPolicyEntry),sizeof(ioDevID), setIntCompare);\
   cache_flush(pol);
#define __PS_INITCHECK(pol) pol->tree

#define __PS_LOOKUP(policy, id) cache_lookup(policy, id)

#else

static void cache_flush(ioPolicyInfo *pol)
{
   int i;
   for (i=0;i<POLICY_CACHE_SIZE;i++) pol->cache[i]=NULL;
}

static void cache_update(struct ioPolicyEntry *cache[], 
			 struct ioPolicyEntry *nw, int from)
{
   if (from) {
      int j;
      for (j=from-1;j>0;j--) cache[j+1]=cache[j];
      cache[0]=nw;
   }
}

static struct ioPolicyEntry* cache_lookup(ioPolicyInfo *pol, ioDevID id)
{
   struct ioPolicyEntry *p;
   int i;
   sign("looking up the cache for device #%i...\n",id);
   for (i=0;i<POLICY_CACHE_SIZE && pol->cache[i];i++) {
      if (id==pol->cache[i]->id) {
         p=pol->cache[i];
         cache_update(pol->cache,p,i);
         return p;
      }
   }
   sign("looking up the tree %x",pol->tree);
   if (p=avlFind(pol->tree,&(id))) {
      cache_update(pol->cache,p,POLICY_CACHE_SIZE-1);
      return p;
   }
}
#endif
#endif

#ifndef __PS_DECL
#error "no policy set implementation defined!"
#endif
