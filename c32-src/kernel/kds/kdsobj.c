/******************************************************************
 ** Support for objects within KDS .                             **
 **--------------------------------------------------------------**
 ** This is a framework for producing objects recognizers from   **
 ** a namer that describes the structure of the object .         **
 **--------------------------------------------------------------**
 ** Initial release: pype - 27.04.02                             **
 ******************************************************************/

/*! \addtogroup KDS2
 *\@{
 */

#include <sys/global.h>
#include <sys/kds.h>
#include <sys/kdsobj.h>
#include <koLib/strbuff.h>


char *kdsStdToString(kdsStdRecognizer *oracle, 
		     kdsObject  obj)
{
  int n;
  char *buf;
  kStringBuffer *sb=sCurrent();

  if (!sb) return "<string buffer required>";  
  enter(DBKDS|DBSUB,"kdsObject::toString()");

  buf=sb->cbuffer+sb->used;
  sb->used+=kprints(buf,sb->max-sb->used,"%s@%x",oracle->_class,obj);
  return xleave(char*, buf);
}

typedef dword (kdsStdGetFct)(kdsObject  obj);
typedef dword (kdsStdSetIDFct)(kdsObject, int);
dword kdsStdLookup(kdsStdRecognizer *oracle, kdsObject obj, 
		   char *action, byte *type)
{
  dword v;
  byte tp;
  kdsValue getter;

  enter(DBKDS|DBSUB,"kdsObject::lookup");
  anykey();
  getter=kdsLookup(oracle->descr,action,&tp);

  sign("returned type=%i",(int)tp);
  if (*action == '*') {
    v=getter.i;
  } else if (tp & KDS_CONSTANT) {
    sign("using constant offset +%x",getter.i);
    anykey();
    v=*((dword*)(obj+getter.i));
  } else if (tp!=KDS_INVALID){
    kdsStdGetFct* getfct=(kdsStdGetFct*)getter.ptr;
    sign("using get function @%x\n",getfct);
    anykey();
    v=getfct(obj);
  }
  sign("resolved value: %i",v);
  anykey();
  *type=tp|KDS_CONSTANT;
  return intleave(v);
}

void kdsStdSetId(kdsStdRecognizer *me, kdsObject obj, int serial)
{
  byte tp;
  kdsValue getter;

  enter(DBKDS|DBSUB,"kdsObject::setID");

  getter=kdsLookup(me->descr,"ID",&tp);
  if (tp & KDS_CONSTANT) {
    sign("using constant offset +%x",getter.i);
    anykey();
    *((dword*)(obj+getter.i))=serial;
  } else if (tp!=KDS_INVALID) {
    kdsStdSetIDFct* setfct=(kdsStdSetIDFct*)getter.i;
    sign("using setID function @%x\n",setfct);
    anykey();
    setfct(obj,serial);
  }
  leave();
}

/* \@} */


#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(kdsStdRecognizer* , NULL)
//! builds a standard recognizer based on a given set.
/*! \ingroup KDS2 
 */
kdsStdRecognizer* kdsSetClass(char* classpath, char* targetpath,
			      kdsToStringFct* tostring,
			      kdsSetIdFct* setid)
{
  byte type;
  kdsNamer *namer=kdsLookup(NULL,classpath,&type).set;
  kdsStdRecognizer *me;

  enter(DBKDS|DBALLOC,"kds::setclass");
  if (!namer || type!=KDS_SET && type!=KDS_OBJECT)
    errlog(KLOG_WARNING,KDSE_BADTYPE,
	   "attempt to use [%s] as class description for [%s]",
	   classpath,targetpath);
  kalloc(KMEM_KDS,sizeof(kdsStdRecognizer));
  *me=(kdsStdRecognizer){
    _class:classpath,
    tostring:/*tostring?:*/kdsStdToString,
    lookup:kdsStdLookup,
    execute:NULL,
    setid:/*setid?:*/kdsStdSetId,
    descr:namer,
  };

  if (kdsRegister(kdsLookup(NULL,targetpath,NULL).set,"?",KPTR(me)))
    return xleave(kdsStdRecognizer*,me);
  else return xleave(kdsStdRecognizer*, NULL);
}
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)
