/*!*********************************************************************
 ** Naming System                                                     **
 **-------------------------------------------------------------------**
 ** Functions that allows the use of a set (btree, hashtable...) for  **
 ** storing bindings between symbolic names (char strings) and values **
 ** in a hierarchical fashion.                                        **
 **-------------------------------------------------------------------**
 ** To Do:                                                            **
 **  - allow sharing of a single "SERIALIZER" by a set of namers      **
 **  - allow use of "a.path?" for registering object recognizer       **
 **  - allow use of "a.path.*" for getting a cursor on a namer        **
 **-------------------------------------------------------------------**
 ** Initial Release: Pype - 14.11.00 -                                **
 ** Last Change: Pype - 24.11.00 - Added "kdsUpdate" & "kdsUnregister"**
 **              pype - 10.2.1 - registering a KDS_SET returns a namer**
 ** pype - 06.9.4 - registering a symbol makes its key interned       **
 ** LAst debug : Pype - 20.10.01 - kds_alloc for btree nodes.         **
 ** pype@1.7.3 : protection against null path                         **
 ***********************************************************************/


#include <sys/global.h>
#include <sys/naming.h>
#include <sys/kdsobj.h>
#include <sys/kds.h>
#include <koLib/bitfield.h>
#include <sys/kalloc.h>
#include <sys/error.h>
#include <mem/blocman.h> // for bmHead and tags.
#include <mem/ppos.h>
#include <sys/domains.h>

#include "noexport.h"



#include "namehelp.c"


//---------------------------------------------------------------------
//! builds a new "namer".
/*! the "namer" can receive at least _hintsize_ records without needing
 *  conversions. _rights_ defines namer properties and access rights for
 *  application programs
 *///------------------------------------------------------------------
kdsNamer *kdsNamerNew(kdsDomain* dom, kdsNamerFlags rights, int hintsize) 
{
  kdsNamer *me;

  enter(DBKDS,"namer::namer");
  sign("allocating a new namer\n");
  me=kdsAlloc(dom,sizeof(kdsNamer));
  if (me) {
    sign("initializing private members\n");
    *me=(kdsNamer) {
      serial:1, // la valeur 0 est exclue de SERIAL.
      max_serial:0xffffffff,
      flags:rights,
      oracle:NULL,
      serializer:me,
      dom:dom,
    };


    sign("initializing the set used for naming\n");
    me->store=vsetNew(dom->vset,hintsize,dom->sizeup,
		       sizeof(kdsBinding),sizeof(kdsKey),
		       (set_compareFct*)kdsCompareKeys);
    if (rights & KDS_HAS_REVERSE_INDEX)
      me->reverse=vsetNew(dom->reverse,hintsize,dom->sizeup,
			   sizeof(kdsReverseBinding),sizeof(dword),
			   (set_compareFct*)kdsCompareValues);
    else me->reverse=NULL;
    
  }
  return xleave(kdsNamer *,me);
}

void kdsNamerKill(kdsNamer *n)
{
  enter(DBKDS,"namer::~namer");
  
  sign("deleting %x using domain %s\n",n,(n&&n->dom)?n->dom->name:"<no namer>");
  
  if (n->store) vsetKill(n->store);
  if (n->reverse) vsetKill(n->reverse);
  kdsFree(n->dom,n);

  leave();
}


/************************************************************************
 *** A.P.I.                                                           ***
 ************************************************************************/
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(kdsNamer*,x)

/*! \defgroup kds microkernel.kds */

/*! \addtogroup kds
 *  Kernel Dynamix System runtime interface.
 * @{
 */

//--------------------------------------------------------------------
//! gets the last (terminal) namer of a path
/*! For the path "abc.efg.xyz", the terminal namer is the one that
 *  holds xyz, i.e. the namer identified by "abc.efd.*"
 *  if TERMINAL is not NULL, it gets a pointer to the xyz string
 *  This function is used in many others, but can also be directly
 *  used through the API.
 *  if "user" is 1, we also checks the terminal namer is accessible at
 *  user level
 *
 *  \todo: handle domain crossing.
 *///-----------------------------------------------------------------
kdsNamer* kdsFindPath(kdsNamer *from, char *path, char **terminal, int user)
{
  kdsNamer *p;
  kdsBinding b;
  char *nextpath;
  enter(DBKDS/*|DBSTORE*/,"namer::path");

  sign("checking path %s",path);
  for (p=from;*(nextpath=_nextToken(path))=='.'; path=nextpath+1) {
    sign("looking up for %s in %x\n",path,p);
    b.key.full=path;
    b.key.hash=kdsHash(path);
    if (!vsetFind(p->store,&b,&b))
      err(KDSE_NOENT);
    sign("checking type for key %s",path);

    if (b.key.kdsFlags == KDS_SET) {
      p=b.value.set;
      if (user && (p->flags & KDS_ACCESSMASK)<KDS_USRREAD)
	errsign(KDSE_ACCESS,"user access denied");
      // stop scanning if a domain boundary is encountered.
      if (p && !kdsCheckDomain(p)) break;


    } else if (b.key.kdsFlags == KDS_OBJECT) {
      break;
    } else errsign(KDSE_NOENT,"bad type %x",b.key.kdsFlags);
  }
  if (terminal) *terminal=path;
  return xleave(kdsNamer*,p);
}

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)

//=======================================================================
//! Adds a binding in a namer
//-----------------------------------------------------------------------
/*! Fails if the name is already present
 *
 * _f_ can change the way _v_ is interpreted:
 *  - if f contains KDS_SET, a new kdsNamer is built (empty) from the
 *    parameters found in v (v&0xff = flags for that namer, v>>8 =
 *    minimal size).
 *  - if f contains KDS_SERIAL, the v value is ignored and the value
 *    truly used is the _serial_ field of the KDS terminal namer.
 *    Moreover, if an inverted index exists, we registers the binding
 *    there too
 *///====================================================================
kStatus kdsRegister(kdsNamer *n, char *path, kdsBindingFlag f, kdsValue val)
{
  kdsBinding b;      // binding we're building
  char *key;         // final key
  kdsNamer *target;  // final namer 
  kStatus ok=FAIL;
  dword v;

  if (!n) n=kdsMain.root;
  enter(DBKDS,"namer::register");
  target=kdsFindPath(n,path,&key,0);
  if (!target) err(KDSE_NOPATH);
  sign("target namer is %x,",target); anykey();

  switch(*key) {
  case '?':
    if (target->oracle) log(KLOG_WARNING,0,"Overriding recognizer %s",path);
    sign("recognizer registering detected\n");
    target->oracle=(kdsRecognizer*)val.ptr;
    sign("recognizer registered\n");
    return intleave(SUCCESS);
  case '#':
    if (target->serializer->reverse)
    errlog(KLOG_WARNING,0,"Attempt to replace reverse index");
    target->reverse=(vset_object*)val.ptr;
    target->flags|=KDS_HAS_REVERSE_INDEX;
    sign("reverse index set up");
    return intleave(SUCCESS);
  case '[':
    return intleave(SUCCESS);
  case ']':
    return intleave(SUCCESS);
  }

  key=kdsIntern(target->dom,key);
  switch(f&(KDS_TYPEMASK|KDS_SERIAL_REQUEST)) {
  case KDS_INVALID:
    kdsDiscard(target->dom,key);
    errlog(KLOG_WARNING,KDSE_REJECTED,"attempt to register an INVALID key!");
  case KDS_OBJECT|KDS_SERIAL_REQUEST:
  case KDS_SERIAL: 
    sign("checking key...");
    ok=_registerSerial(target,key,f,val);
    break;

  case KDS_SET:
    sign("making new namer...");
    ok=_createSubset(target,key,val);
    break;

  case KDS_ATOMIC|KDSA_RAW:
    sign("checking magic ID...");
    if ((((bmHead*)val.ptr)-1)->magic.id!=BLOC_MAGIC_TAG)
      errlog(KLOG_WARNING,KDSE_REJECTED,"attempt to register an invalid RAW structure");
    else {
      (((bmHead*)val.ptr)-1)->magic.id=KRAW_MAGIC_TAG;
    }
    /* purposefully goes on to default */
  default:
    v=val.i;
    sign("making the binding");
    kdsMakeBinding(key,v,f,&b);
    
    sign("try to add it...");
    ok=vsetAdd(target->store,&b);
    break;
  }
  if (ok) kdsValidate(target->dom, key);
  else kdsDiscard(target->dom, key);

  sign(ok?"all done\n":"failed\n");
  return intleave(ok);
}

//---------------------------------------------------------------------
//! retrieves a value in a namer
/*! If _type_ is not NULL and if the binding is found, _type_ is 
 *  filled with the record type.
 *  If the binding cannot be found, the value returned is zero and 
 *  _type_ gets KDS_INVALID
 *  
 *  NULL path is always INVALID.
 *///------------------------------------------------------------------
kdsValue kdsLookup(kdsNamer *n, char *path, byte *type)
{
  kdsBinding b;      // target for the binding
  char *key;         // terminal key
  kdsNamer *target;  // terminal namer
  dword val=0;
  byte tp=KDS_INVALID;
  
  enter(DBKDS,"namer::lookup");
  if (!path) goto getout;
  if (!n) n=kdsMain.root;
  sign("looking for %s into %x\n",path, n);
  target=kdsFindPath(n,path,&key,0);
  sign("target namer is %x, final key is %x(%s)\n",
	target,key,target?key:"<invalid>");

  if (!target) goto getout;

  if (!kdsCheckDomain(target)) {
    val=kdsRemoteLookup(target->dom, target,key,&tp).i;
    goto getout;
  }


  if (*key=='*') {
    val=(dword)vsetMap(target->store);
    tp=KDS_ATOMIC|KDSA_POINTER;
    goto getout;
  } 

  b.key.full=key;
  b.key.hash=kdsHash(key);
  if (vsetFind(target->store,&b,&b)) {
    if (b.key.kdsFlags==KDS_OBJECT) {
      /** _objectLookup will have to check the oracle is present. */
      val=_objectLookup(target->oracle, b.value.ptr, 
			 _nextToken(key),&tp);
    } else {
      tp=b.key.kdsFlags;
      val=b.value.i;
    } 
  }
  
getout:
  sign("type:%i, value:%x",tp,val);
  if (type) *type=tp;
  leave();
  return (kdsValue){i:val};
}

//---------------------------------------------------------------
//! updates the value of a "variable".
/*! This is possible only if the registering is not KDS_CONSTANT
 *///------------------------------------------------------------
kStatus kdsUpdate(kdsNamer *n, char *path, kdsValue val)
{
  kdsBinding b;      // liaison ,A`(B construire
  kdsNamer *target;
  char *key;
  byte type;

  enter(DBKDS,"namer::update");
  if (!n) n=kdsMain.root;
  target=kdsFindPath(n,path,&key,0);
  if (!target) return intleave(FAIL);

  kdsLookup(target, key, &type);
  if ((type & KDS_CONSTANT) || (type & KDS_TYPEMASK)==KDS_SET ||
      (type & KDS_TYPEMASK)==KDS_SERIAL)
    //      return intleave(FAIL);
    err(KDSE_CONST);
  
  b.key.full=key;
  b.key.hash=kdsHash(key);
  b.key.kdsFlags=type;
  b.value=val;
  return intleave(vsetUpdate(target->store,&b));
}
  
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(char*,x)

//--------------------------------------------------------------
//! looks for a key from a serial ID
/*! we only looks in KDS_SERIAL bindings. usually, the path is
 *  a ".*" or "." terminated
 *  If the serial key is not located in the target namer, then 
 *  we'll 
 *///-----------------------------------------------------------
char *kdsRLookup(kdsNamer *n, char *path,int uid, byte *type)
{
  kdsNamer *target;  // namer terminal
  char *ret=NULL;
  enter(DBKDS,"namer::Rlookup");
  
  if (!n) n=kdsMain.root;
  target=kdsFindPath(n,path,NULL,0);
  sign("reverse-lookup %x into %x\n",uid,target);
  if (!target)
    err(KDSE_NOPATH);
  switch(target->flags & ~(KDS_ACCESSMASK|KDS_UNIFORM)) {
  case KDS_HAS_REVERSE_INDEX:
  case KDS_HAS_REVERSE_INDEX|KDS_COMMON_SERIALS: {
    kdsReverseBinding rb={uid};
    
    sign("using reverse index\n");
    if (!vsetFind(target->serializer->reverse,&rb,&rb))
      errsign(KDSE_NOPATH,"serial number doesn't exist!");

    sign("found %s\n",rb.fullkey);
    if (rb.holder.raw&KDS_OBJECT) {
      rb.holder.raw&=~KDS_OBJECT;
      sign("handling an object reverse lookup");

      return xleave(char*, kdsLookup(rb.holder.set,rb.fullkey,type).str);
      
    } else {
      if (rb.holder.set != target && sCurrent()) {
	_createLongName(rb.holder.set,target);
	sAppend(sCurrent(),rb.fullkey);
	ret=sString(*sCurrent());
	log(KLOG_DEBUG,0,"rlookup: created long name %s into strbuff",
	    ret);

      } else
	ret=rb.fullkey;
    }
    break;
  } 
  case KDS_COMMON_SERIALS:
    errlog(KLOG_ERROR,KDSE_BADTYPE,
	   "request %s: set has common serials but no index\n",path);
  default: {
      xsetcursor_object *cur=vsetMap(target->store);
      kdsBinding *b;
      void* (*move)(xsetcursor_object*,setMove)=cur->_class->move;
      
      sign("no reverse index, sweeping...\n");
      for(b=(kdsBinding*)move(cur,SET_SEEKBOF);b;
	  b=(kdsBinding*)move(cur,SET_SEEKNEXT)) {
	if ((b->key.kdsFlags & KDS_TYPEMASK) == KDS_SERIAL &&
	    (b->value.i == uid))
	  break;
	sign(".");
      }
      sign("done\n");
      if (b) {
	ret=b->key.full;
	sign("found %s\n",ret);
      }
      cur->_class->kill(cur);
    }
  }
  if (type) *type=KDS_ATOMIC|KDSA_ALPHA;
  leave();
  return ret;
}

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)

//-------------------------------------------------------------------
//! removes a key from a set
/*! When the key identifies an object, we will try to call the object
 *  destructor by executing "~" on it (with no parameter).
 *///----------------------------------------------------------------
kStatus kdsUnregister(kdsNamer *n, char *path)
{
  kdsNamer *target;  // namer terminal
  char *key;
  kdsBinding b;

  enter(DBKDS,"namer::unregister");
  if (!n) n=kdsMain.root;
  target=kdsFindPath(n,path,&key,0);
  if (!target)// return intleave(FAIL);
    err(KDSE_NOPATH);
  b.key.full=key;
  b.key.hash=kdsHash(key);
  /** shouldn't we prevent the removal of CONSTants ? */
  {
    byte type;
    kdsObject obj;

    if ((obj=kdsLookup(target,key,&type).ptr) &&
	(type==KDS_OBJECT && obj && 
	 target->oracle && target->oracle->execute)) {
      sign("calling %s::~%s(%x) first.\n",target->oracle->_class,
	   target->oracle->_class,obj);
      target->oracle->execute(target->oracle,obj,"~",NULL);
    }	
    else if (type==(KDS_ATOMIC|KDSA_RAW) && obj) {
      bmHead *bh=((bmHead*)obj)-1;
      bh->magic.id=BLOC_MAGIC_TAG;
    }
  }
  return intleave(vsetDel(target->store,&b));
}

/*! @} */

void *kdsDoCheck(char *path)
{
  void *p=kdsLookup(NULL,path,NULL).ptr;
  if (!p) log(KLOG_SEVERE,KDSE_NOENT,"KDS auto-retrieve failed:\"%s\"",path);
  return p;
}


#include "../tests/kdstest.c"
/************************************************************************
 *** INITIALISATION STUFFESS                                          ***
 ************************************************************************/

/**** modinit_h ****/
kStatus kdsProfileResults()
{
#ifdef __PROFILE__
  log(KLOG_LOG,0,"KDS compare : %i calls, %i strings, hash efficience: %i%%",
      kdsAllCompare,kdsFullCompare,(int)100-(100*kdsFullCompare)/kdsAllCompare);
#endif
  return SUCCESS;
}

/**** modinit_h ****/
kStatus kdsInit()
{
  int i;
  char *c;
  enter(DBMAIN|DBKDS,"kdsInit");
  sign("setting StopChars\n");
  bitSet(kdsStopChars,0,1);
  for(c=KDS_STOPCHARS;*c;c++)
    bitSet(kdsStopChars,*c,1);
  sign("setting Valid Chars\n");
  for(i='A';i<='Z';i++)
    bitSet(kdsValidChars,i,1);
  for(i='a';i<='z';i++)
    bitSet(kdsValidChars,i,1);
  for(c=KDS_VALIDCHARS;*c;c++)
    bitSet(kdsValidChars,*c,1);
  sign("ok\n");

  sign("starting the kdsVsetClass\n");
  vset_addClass(&(kdsMain.vset),&_kdsDefaultClass);
  vset_addClass(&(kdsMain.reverse),&_kdsReverseClass);

  sign("building main namer\n");
  kdsMain.root=kdsNamerNew(&kdsMain,KDS_USRNONE,0);
  kdsMain.root->parent=kdsMain.root;
  leave();
  return  (int)kdsMain.root;
}

static ppoCloneFct _klone;
static ppoRestoreFct _kreate;

void *_klone(void *ref, struct ppoEntry *pe)
{
  log(KLOG_DEBUG,0,"nothing to be done to backup kds://local");
  return NULL;
}

void *_kreate(void *tmp, struct ppoEntry *pe)
{
  kdsNamer *_new=kdsNamerNew(&kdsMain,KDS_USRNONE,0);
  enter(DBKDS|DBMEM,"kds://local::kreate");
  sign("copying %x to %x",_new,pe->reference);

  memcpy(pe->reference, _new, sizeof(kdsNamer));
  sign("freeing %x",_new);
  kfree(_new);

  kdsRegister(pe->reference,"moclass",KMKSET(0,0));
  return xleave(void*,pe->reference);
}


/**** modinit_h ****/
kStatus kdsLocalInit()
{
  kdsNamer *oldlocal=NULL;
  kdsNamer *newlocal=NULL;
  kdsBinding b;     

  struct ppoEntry pe={
    pname: "kds://local", 
    PPO_AUTOALLOC(sizeof(kdsNamer)),
    PPO_SERIALIZE(_klone,_kreate)
  };
  
  enter(DBINIT,"kds::local");
  
  oldlocal=kdsLookup(NULL,"local",NULL).set;
  sign("former kds://local@%x\n",oldlocal);
  if (!ppoRegister(&pe)) 
    errlog(KLOG_ERROR,0,"cannot register ppo object %s",pe.pname);
  newlocal=pe.reference;
  *newlocal=*oldlocal;
  oldlocal->parent=(void*)0xdeadbeef;
  {
    /** we need to fix 'parent' references !! */
    struct xsetcursor_object *c;
    kdsBinding *b=NULL;
    c=kdsLookup(newlocal,"*",NULL).ptr;
    for (b=c->_class->move(c,SET_SEEKBOF);b;
	 b=c->_class->move(c,SET_SEEKNEXT)) {
      if ((b->key.kdsFlags&KDS_TYPEMASK)==KDS_SET) {
	b->value.set->parent=newlocal;
      }
    }
    c->_class->kill(c);
  }

  sign("copied bits for kds://local to %x\n",newlocal);

  b.key.full="local";
  b.key.hash=kdsHash("local");
  b.key.kdsFlags=KDS_SET;
  b.value=(kdsValue){set:newlocal};
  
  sign("updating the root entry");
  if (!vsetUpdate(kdsMain.root->store,&b))
    errsign(0,"failed to updated kds://local");

  sign("releasing the old structure");
  kfree(oldlocal);

  return intleave(SUCCESS);
}



/**** modinit ****
      {"KDS:Naming",INIT_STAGE3|INIT_CORE,kdsInit},
      {"KDS:Naming (profiling)",INIT_STAGE4|INIT_MISC,kdsProfileResults},
      {"kds://local",INIT_STAGE4|INIT_MEM,kdsLocalInit},
******************/
