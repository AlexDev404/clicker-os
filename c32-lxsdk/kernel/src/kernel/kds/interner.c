/*******************************************************************
 ** Symbols names manager                                         **
 **---------------------------------------------------------------**
 ** the Interner allows grouping in a single memory region of     **
 ** every KDS variables names from EVERY modules, while insuring  **
 ** that a name will not appear many times (so we do not a little **
 ** memory optimisation and don't turn KDS in a memory-hogger)    **
 *******************************************************************/
//#define __NO_DEBUG__
#include <sys/global.h>
#include <sys/kds.h>
#include <sys/domains.h>
#include "noexport.h"

//--------------------------------------------------------------------
//! intialises interner again
/*! When done with loading a module, the temporary NAmer used for  
 *  symbols internement can be flushed. 
 *  Interned strings remain in the interner, but we "forget" they're
 *  already here (tradeof between redundancy and ease-of-use)
 *///-----------------------------------------------------------------
void kdsFlushInterner(kdsDomain* dom) {
  enter(DBKDS|DBSTORE,"kdsInterner::Flush");
  if (!dom->interner) {
    sign("first-time building...");
    dom->interner=(kdsNamer*)kdsNamerNew(dom,0,0);
    sign("interner @ %x\n",dom->interner);
  }
    
#ifndef __KDS_NEVER_FLUSH_INTERNER__
  else {
    sign("flushing...");
    kdsNamerKill(dom->interner);
    if ((dom->interner=(kdsNamer*)kdsNamerNew(dom,0,0)))
      fatal("cannot flush interner");
    sign("done\n");
  }
#endif
  leave();
}



//! Copies a string into KDS' internal mempory
/*! the binding between str and kdsIntern(str) is registered in 
 *  an internal Namer. If the same 'str' is given further, we 
 *  *won't* copy the string twice ;)
 */
char *kdsIntern(kdsDomain* dom,char *str) 
{
  char *target=NULL;
  int len;

  enter(DBKDS|DBSTORE,"Intern::Intern");
  anykey();
  sign("first looking up for %s...",str);
  if ((target=kdsLookup(dom->interner,str,NULL).str)) {
    sign("already present at %x\n",target);
    return xleave(char*,target);
  }
  
  sign("new\n");
  len=strlen(str);

  if((target=kdsAlloc(dom,len+1))) {
    memcpy(target,str,len);
    target[len]=0;
    sign("got location %x\n",target);
#ifdef __PARANOIA__
    if ((dword)target>0x400000)
	log(KLOG_WARNING,0,"weird location for interned\n");
#endif
  } else {
    log(KLOG_PANIC,0,"cannot intern symbol '%s' into %s",str,dom->name);
    fatal("interner failed");
  }
  

  return xleave(char*,target);
}

//! confirm using the symbol
char* kdsValidate(kdsDomain* dom,char *i)
{
  
  enter(DBKDS|DBSTORE,"Intern::Validate");
  if (kdsLookup(dom->interner,i,NULL).ptr) {
    sign("old symbol validation aborted\n");
  } else {
    kdsBinding b;
    kdsMakeBinding(i,(unsigned)i,KDS_ATOMIC|KDSA_POINTER,&b);
    sign("recording association between %s and %x",i,i);
    vsetAdd(dom->interner->store,&b);
  }
  leave();
  return i;
}

//! cancel a symbol registration.
void kdsDiscard(kdsDomain* dom,char *i)
{
  enter(DBKDS|DBSTORE,"Intern::Discard");
  if (kdsLookup(dom->interner,i,NULL).ptr) {
    sign("old symbol discard aborted\n");
  } else {
    kdsFree(dom,i);
  }
  leave();
}
      
