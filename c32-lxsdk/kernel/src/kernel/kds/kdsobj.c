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
    tostring:(tostring)?tostring:(kdsToStringFct*)kdsStdToString,
    lookup:(kdsLookupFct*)kdsStdLookup,
    execute:NULL,
    setid:(setid)?setid:(kdsSetIdFct*)kdsStdSetId,
    descr:namer,
  };

  if (kdsRegister(kdsLookup(NULL,targetpath,NULL).set,"?",KPTR(me)))
    return xleave(kdsStdRecognizer*,me);
  else return xleave(kdsStdRecognizer*, NULL);
}

void kdsOWunimplemented()
{
  log(KLOG_WARNING,0,"call to unimplemented feature of kdsObjectWrapper");
}

struct kdsObjectWrapper {
  kdsNamer *holder;
  kdsRecognizer *oracle;
  kdsObject object;
};

struct setcursor_object* kdsOWmap(struct kdsObjectWrapper* ow)
{
  enter(DBKDS|DBSTORE,"kdsObjectWrapper::map");
  sign("creating a cursor");
  return xleave(struct setcursor_object*,
		ow->oracle->lookup(ow->oracle,ow->object,"*",NULL));
}


kStatus kdsOWfind(struct kdsObjectWrapper* ow,
		kdsKey* key, kdsBinding *target)
{
  byte type;
  dword val;
  enter(DBKDS|DBSTORE,"kdsObjectWrapper::find");

  sign("looking up in (%s@%x) for %s...\n",
       ow->oracle->_class, ow->object, key->full);
  anykey();
  val=ow->oracle->lookup(ow->oracle,ow->object,key->full,&type);
  sign("returned %x (type %i)\n",val, type);
  if (type && target) {
    sign("filling result into target\n");
    *target=(kdsBinding){
      key:(kdsKey){
	kdsFlags:type,
	hostFlags:0,
	hash:0,
	full:key->full,
      },
      value:(kdsValue){
	i:val,
      },
    };
    return intleave(SUCCESS);
  } return intleave(FAIL);
}

kStatus kdsOWdtor(struct kdsObjectWrapper* ow) {
  enter(DBKDS|DBSTORE,"kdsObjectWrapper::~kdsObjectWrapper");

  if (ow) kfree(ow);
  return intleave(SUCCESS);

}

xset_class xsetKdsObjectWrapperClass = {
  flag:SET_COPY,
  ctor: (set_constructor*)kdsOWunimplemented,
  dtor: (set_destructor*) kdsOWdtor,
  add:  (xset_addMethod*)  kdsOWunimplemented,
  del:  (xset_delMethod*)  kdsOWunimplemented,
  find: (xset_findMethod*) kdsOWfind,
  map:  (xset_mapMethod*)  kdsOWmap,
  xctor: (xset_constructor*) kdsOWunimplemented,
  update:  (xset_updateMethod*) kdsOWunimplemented,
};


kdsNamer* kdsWrapObject(kdsNamer *holder, kdsObject obj)
{
  kdsNamer *me=NULL;
  vset_object *myvstore=NULL;
  struct kdsObjectWrapper *wrapper=NULL;

  enter(DBKDS,"namer::namer(object)");
  sign("allocating a new namer\n");
  me=(kdsNamer*)kalloc(KMEM_KDS,sizeof(kdsNamer));
  myvstore=(vset_object*)kalloc(KMEM_USER,sizeof(vset_object));
  wrapper=(struct kdsObjectWrapper*)
	kalloc(KMEM_USER,sizeof(struct kdsObjectWrapper));
  if (me && myvstore && wrapper) {
    sign("creating namer @%x\n",me);
    *me=(kdsNamer){
      store:myvstore,
    };
    *(me->store)=(vset_object){
      set:(xset_object*)wrapper,
      active:&xsetKdsObjectWrapperClass,
    };
    sign("creating wrapper @%x\n",wrapper);
    wrapper->holder=holder;
    wrapper->oracle=holder->oracle;
    wrapper->object=obj;
    sign("returning namer\n");
    return xleave(kdsNamer *,me);
  }
  if (me) kfree(me);
  if (myvstore) kfree(myvstore);
  if (wrapper) kfree (wrapper);

}


#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)
