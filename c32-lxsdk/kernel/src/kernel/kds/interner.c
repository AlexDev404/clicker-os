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

kdsNamer *kdsInterner=NULL;

//--------------------------------------------------------------------
//! intialises interner again
/*! When done with loading a module, the temporary NAmer used for  
 *  symbols internement can be flushed. 
 *  Interned strings remain in the interner, but we "forget" they're
 *  already here (tradeof between redundancy and ease-of-use)
 *///-----------------------------------------------------------------
void kdsFlushInterner() {
  enter(DBKDS|DBSTORE,"kdsInterner::Flush");
  if (!kdsInterner) {
    sign("first-time building...");
    kdsInterner=(kdsNamer*)kdsNamerCtor(0,0);
    sign("interner @ %x\n",kdsInterner);
  }
    
#ifndef __KDS_NEVER_FLUSH_INTERNER__
  else {
    sign("flushing...");
    kdsNamerDtor(kdsInterner);
    if (kdsInterner=(kdsNamer*)kdsNamerCtor(0,0))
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
char *kdsIntern(char *str) 
{
  char *target=NULL;
  int len;

  enter(DBKDS,"Intern::Intern");

  sign("first looking up for %s...",str);
  if (target=kdsLookup(kdsInterner,str,NULL).str) {
    sign("already present at %x\n",target);
    return xleave(char*,target);
  }
  
  sign("new\n");
  len=strlen(str);

  if(target=kalloc(KMEM_KDS,len+1)) {
    memcpy(target,str,len);
    target[len]=0;
    sign("got location %x\n",target);
    // paranoia check
    if ((dword)target>0x400000)
	log(KLOG_WARNING,0,"weird location for interned\n");
  }
  return xleave(char*,target);
}

//! confirm using the symbol
char* kdsValidate(char *i)
{
  
  enter(DBKDS,"Intern::Validate");
  if (kdsLookup(kdsInterner,i,NULL).ptr) {
    sign("old symbol validation aborted\n");
  } else {
    sign("recording association between %s and %x",i,i);
    kdsRegister(kdsInterner,i,KDS_ATOMIC|KDSA_POINTER,(kdsValue){str:i});
  }
  leave();
  return i;
}

//! cancel a symbol registration.
void kdsDiscard(char *i)
{
  enter(DBKDS,"Intern::Discard");
  if (kdsLookup(kdsInterner,i,NULL).ptr) {
    sign("old symbol discard aborted\n");
  } else {
    kfree(i);
  }
  leave();
}
      
