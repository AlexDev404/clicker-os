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
 ** LAst debug : Pype - 20.10.01 - kds_alloc for btree nodes.         **
 ***********************************************************************/


#include <sys/global.h>
#include <sys/naming.h>
#include <sys/kdsobj.h>
#include <sys/kds.h>
#include <koLib/bitfield.h>
#include <sys/kalloc.h>
#include <sys/error.h>



kdsNamer *kdsNamerCtor(kdsDomain*, kdsNamerFlags rights, int hintsize);
void kdsNamerDtor(kdsNamer *n);


#include "namehelp.c"


//---------------------------------------------------------------------
//! builds a new "namer".
/*! the "namer" can receive at least _hintsize_ records without needing
 *  conversions. _rights_ defines namer properties and access rights for
 *  application programs
 *///------------------------------------------------------------------
kdsNamer *kdsNamerCtor(kdsDomain* dom, kdsNamerFlags rights, int hintsize) 
{
  kdsNamer *me;

  enter(DBKDS,"namer::namer");
  sign("allocating a new namer\n");
  me=dom->alloc(sizeof(kdsNamer));
  if (me) {
    sign("initializing the set used for naming\n");
    me->store=vsetCtor(dom->vset,hintsize,dom->sizeup,
		       sizeof(kdsBinding),sizeof(kdsKey),
		       (comparer*)kdsCompareKeys);
    if (rights & KDS_HAS_REVERSE_INDEX)
      me->reverse=vsetCtor(dom->reverse,hintsize,dom->sizeup,
			   sizeof(kdsReverseBinding),sizeof(dword),
			   (comparer*)kdsCompareValues);
    else me->reverse=NULL;
    
    sign("initializing private members\n");
    me->serial=1; // la valeur 0 est exclue de SERIAL.
    me->max_serial=0xffffffff;
    me->flags=rights;
    me->oracle=NULL;
    me->serializer=me;
    me->dom=dom;
  }
  return xleave(kdsNamer *,me);
}

void kdsNamerDtor(kdsNamer *n)
{
  enter(DBKDS,"namer::~namer");
  
  sign("deleting %x using domain %s\n",n,(n&&n->dom)?n->dom->name:"<no namer>");
  
  if (n->store) vsetDtor(n->store);
  if (n->reverse) vsetDtor(n->reverse);
  n->dom->free(n);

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
  kdsBinding b;      // liaison à construire
  char *key;         // clé terminale
  kdsNamer *target;  // namer terminal
  kdsNamer *built=NULL;
  kStatus ok;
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

  sign("handling special types\n");
  switch(f&(KDS_TYPEMASK|KDS_SERIAL_REQUEST)) {
  case KDS_INVALID:
    errlog(KLOG_WARNING,KDSE_REJECTED,"attempt to register an INVALID key!");
  case KDS_OBJECT|KDS_SERIAL_REQUEST:
  case KDS_SERIAL: 
    sign("checking key...");
    return intleave(_registerSerial(target,key,f,val));

  case KDS_SET:
    sign("making new namer...");
    return intleave(_createSubset(target,key,val));

  default:
    v=val.i;
    break;
  }
  sign("making the binding");
  kdsMakeBinding(key,v,f,&b);

  sign("try to add it...");
  ok=vsetAdd(target->store,&b);

  sign(ok?"all done\n":"failed\n");
  return intleave(ok);
}

//---------------------------------------------------------------------
//! retrieves a value in a namer
/*! If _type_ is not NULL and if the binding is found, _type_ is 
 *  filled with the record type.
 *  If the binding cannot be found, the value returned is zero and 
 *  _type_ gets KDS_INVALID
 *///------------------------------------------------------------------
kdsValue kdsLookup(kdsNamer *n, char *path, byte *type)
{
  kdsBinding b;      // reçoit la liaison.
  char *key;         // clé terminale
  kdsNamer *target;  // namer terminal
  dword val=0;
  byte tp=KDS_INVALID;
  
  kStatus ok;
  
  enter(DBKDS,"namer::lookup");
  
  if (!n) n=kdsMain.root;
  sign("looking for %s into %x\n",path, n);
  target=kdsFindPath(n,path,&key,0);
  sign("target namer is %x, final key is %x(%s)\n",
	target,key,target?key:"<invalid>");

  if (!target) goto getout;

  if (*key=='*') {
    val=(dword)vsetMap(target->store);
    tp=KDS_ATOMIC|KDSA_POINTER;
    goto getout;
  } 

  b.key.full=key;
  b.key.hash=kdsHash(key);
  if (vsetFind(target->store,&b,&b)) {
    if (b.key.kdsFlags==KDS_OBJECT && target->oracle) {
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
  kdsBinding b;      // liaison à construire
  kdsNamer *target;
  char *key;
  byte type;

  enter(DBKDS,"namer::update");
  if (!n) n=kdsMain.root;
  target=kdsFindPath(n,path,&key,0);
  if (!target) return intleave(FAIL);

  kdsLookup(target, key, &type);
  if ((type & KDS_CONSTANT) || (type & KDS_TYPEMASK==KDS_SET) ||
      (type & KDS_TYPEMASK==KDS_SERIAL))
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
	if ((b->key.kdsFlags & KDS_TYPEMASK == KDS_SERIAL) &&
	    (b->value.i == uid))
	  break;
	sign(".");
      }
      sign("done\n");
      if (b) {
	ret=b->key.full;
	sign("found %s\n",ret);
      }
      cur->_class->dtor(cur);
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
  kdsMain.root=kdsNamerCtor(&kdsMain,KDS_USRNONE,0);
  leave();
  return  (int)kdsMain.root;
}

/**** modinit ****
      {"KDS:Naming",INIT_STAGE3|INIT_CORE,kdsInit,kdsTest},
      {"KDS:Naming (profiling)",INIT_STAGE4|INIT_MISC,kdsProfileResults},
******************/
