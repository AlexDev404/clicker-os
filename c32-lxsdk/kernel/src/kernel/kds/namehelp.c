/*!*********************************************************************
 ** Naming System  Helper                                             **
 **-------------------------------------------------------------------**
 ** Functions that allows the use of a set (btree, hashtable...) for  **
 ** storing bindings between symbolic names (char strings) and values **
 ** in a hierarchical fashion.                                        **
 ** This 'helper' file will hold every non-api functions needed by    **
 ** its master file (naming.c)                                        **
 **-------------------------------------------------------------------**
 ** To Do:                                                            **
 **  - allow sharing of a single "SERIALIZER" by a set of namers      **
 **  - allow use of "a.path?" for registering object recognizer       **
 **  - allow use of "a.path.*" for getting a cursor on a namer        **
 **-------------------------------------------------------------------**
 ** Initial Release: Pype - 26.04.02 - extracted from naming.c        **
 ** Last Change:                                                      **
 ** LAst debug :                                                      **
 ***********************************************************************/

#define __PROFILE__
#define __KDS_DEFAULT_BTREE__

#include <koLib/strbuff.h>
#include <koLib/mempool.h>
#include <sys/tracking.h>

/***********************************************************************
 ** Generic functions to manipulate kdsBindings ...                   **
 ***********************************************************************/

#define isStop(x) bitGet(kdsStopChars,x)
#define isValid(x) bitGet(kdsValidChars,x)

//! mask for valid characters and stop characters.
/*! These arrays must be initialised when starting the module
*/
dword kdsStopChars[256/dword_width];
dword kdsValidChars[256/dword_width];

#ifdef __PROFILE__
int kdsAllCompare;
int kdsFullCompare;
#endif

kdsKey kdsMinkey={full:"", hash:0};

//---------------------------------------------------------------------------
//! comparison functions for kds bindings
/*! This functions stops on \000 character, but also for every 'stop' char
 *  -> For this function, strings "abcd" & "abcd.efgh" are identical !
 *///------------------------------------------------------------------------

int kdsCompareKeys(kdsBinding *k1, kdsBinding *k2)
{
  int r;
  kdsAllCompare++;
  sign("cmp: %x(%s) vs %x(%s)",
	k1->key.full,k1->key.full,k2->key.full,k2->key.full);
  if ((r=k1->key.hash-k2->key.hash)) {
#ifdef __PROFILE__
    sign("#%x != #%x\n",k1->key.hash,k2->key.hash);
#endif
    return r;
  }
  else {
    char *c1,*c2;
    sign("<chars>\n",r);
#ifdef __PROFILE__
    kdsFullCompare++;
#endif
    for(c1=k1->key.full,c2=k2->key.full;
	*c1==*c2 && !isStop(*c1) && !isStop(*c2);
	c1++,c2++);
    return (isStop(*c1)?0:*c1) - (isStop(*c2)?0:*c2);
  }
}

void kdsShow(kdsBinding *b)
{
  sign("%i#%s",b->key.hash,b->key.full);
}


kdsReverseBinding kdsRminkey = {value:0};

static
int kdsCompareValues(kdsReverseBinding *k1, kdsReverseBinding *k2)
{
  enter(DBKDS/*|DBSTORE*/,"kdsReverse::compare");
  sign("%x(%i) vs %x(%i)", k1,k1->value, k2, k2->value);
  return intleave(k1->value - k2->value);
}

int kdsNextSize(int currsize)
{
  return (currsize+1)*2;
}


/***********************************************************************
 ** Parameters for building the first class used by the namer's       **
 ** virtual set                                                       **
 ***********************************************************************/

#ifdef __KDS_DEFAULT_BTREE__
#include <koLib/setBtree.h>

void* _kds_alloc(kdsDomain *d, unsigned size)
{
  enter(DBMEM|DBKDS,"kds::alloc");
  return xleave(kalloc(KMEM_KDS,size));
}

void* _kds_alloc_tree(unsigned size)
{
  return kalloc(KMEM_KDS,size);
}

void _kds_free(kdsDomain *d, void *ptr) 
{
  kfree(ptr);
}


kdsDomain kdsMain = {
  name:"kds://",
  root: NULL,
  vset: NULL,
  reverse: NULL,
  sizeup: kdsNextSize,
  pool: (kPool) {
    alloc: (kPoolAllocFct*)_kds_alloc,
    free:  (kPoolFreeFct*)_kds_free,
    heap: NULL,
  },
  interner: NULL,
  owner:NULL,
};  


/*! Definition of btrees structure:
 * tells the size of keys, the function to compare them and provide
 * an "allocator" that will do the right allocation (in KMEM_KDS)
 */

setBtInfos kdsDefaultNodeNfo={
  max:16,
  size:sizeof(kdsKey)+sizeof(void*),
  keypos:0,
  cmp:(set_compareFct*)kdsCompareKeys,
  newnode:&kdsMain.pool,
  minkey:&kdsMinkey,
};
setBtInfos kdsDefaultLeafNfo={
  max:8,
  size:sizeof(kdsBinding),
  keypos:0,
  cmp:(set_compareFct*)kdsCompareKeys,
  newnode:&kdsMain.pool,
  minkey:&kdsMinkey,
};

//! initialisation parameters for sets.
struct btXinit kdsBtInit={
	&kdsDefaultNodeNfo,
	&kdsDefaultLeafNfo,
	_kds_alloc_tree,
};

vset_class _kdsDefaultClass={
  (xset_class*) &setBtreeClass,
  &kdsBtInit,
  0xffffffff
};

/*! Definition of btrees structure:
 * tells the size of keys, the function to compare them and provide
 * an "allocator" that will do the right allocation (in KMEM_KDS)
 */

setBtInfos kdsReverseNodeNfo={
  16,sizeof(dword)+sizeof(void*),0,(set_compareFct*)kdsCompareValues,&kdsMain.pool
};
setBtInfos kdsReverseLeafNfo={
  8,sizeof(kdsReverseBinding),0,(set_compareFct*)kdsCompareValues,&kdsMain.pool
};

//! initialisation parameters for sets.
struct btXinit kdsBtRevInit={
	&kdsReverseNodeNfo,
	&kdsReverseLeafNfo,
	_kds_alloc_tree,
};

vset_class _kdsReverseClass={
  (xset_class*) &setBtreeClass,
  &kdsBtRevInit,
  0xffffffff
};

#endif

  


/********************************************************************
 *** MISCELLANEOUS                                                ***
 ********************************************************************/


//-----------------------------------------------------------
//! computes a 'hash' value of the function name ( 24 bits).
//  it should not be too worse ;)
dword kdsHash(char *name) {
  int i;
  dword h=0;
  //  sign("hashed value for [%s](%i):",name,strlen(name));
  for(i=0; !isStop(*name); i++, name++) {
    h+=(*name)<<(4*(i%5));
    //    sign("%c",*name);
  }
  //  sign(" is %x\n",h);
  return h & 0xffffff;
}

//--------------------------------------------------------------------
//! creates a binding between a name and a value.
/*! watch out: this is *MAKE* binding and not *NEW* binding, so
 *  do *not* excpect any memory allocation from this function: it
 *  just initialize the structure located at TGT and returns it
 * (for convenience)
 */
kdsBinding *kdsMakeBinding(char *name, dword value, kdsBindingFlag f, 
			 kdsBinding *tgt)
{
  enter(DBKDS|DBMISC|DBSTORE,"kds:makeBinding");
  tgt->key.full=name;
  tgt->value.i=value;
  sign("hashing key %s\n",name);
  tgt->key.hash=kdsHash(name);
  tgt->key.kdsFlags=f;
  sign("flags are %x\n",tgt->key);
  return xleave(tgt);
}

//------------------------------------------------------------------
//! Advance to the next 'stop' symbol in a string and returns a
/*! pointer to that symbol.
 *///---------------------------------------------------------------
char *_nextToken(char *c)
{
  enter(DBKDS|DBMISC|DBSTORE,"kds::nextToken");
  sign("got the path %s",c);
  while(isValid(*c) && !isStop(*c))
    c++;
  sign("Stop Char is %i, [%s]",*c,c);
  leave();
  return c;
}
//------------------------------------------------------------------------
//! does the job of registering a serial item instead of kdsRegister.
/*! This function should be called when the requested typed is KDS_SERIAL
 *  (for serial number generation) or if the KDS_SERIAL_REQUEST flag is
 *  set (registers an object, but generates and return a serial number,
 *  the caller will get that serial number and insert it at a specific
 *  position of its object.
 *///--------------------------------------------------------------------
static kStatus _registerSerial(kdsNamer *target, char* key,
			kdsBindingFlag f, kdsValue val)
{
  dword v;
  kdsBinding b;
  byte type=KDS_INVALID;
  kdsNamer *serializer;

  enter(DBKDS|/*DBSTORE|*/DBMISC,"kds::register(SERIAL)");

  if (!(v=kdsLookup(target,key,&type).i) && type==KDS_INVALID) {
    serializer=(target->flags&KDS_COMMON_SERIALS)?target->serializer:target;
    sign("getting new UID (target=%x, serializer=%x, flags=%x):",
	  target,serializer,target->flags);
    if (serializer->serial!=serializer->max_serial)
	v=serializer->serial++;
    else errka(0,"KDSserial: counter overflow on <%x>",target);

    sign("UID=%x\n",v);
  } else {
    if (type!=KDS_SERIAL) {
      errka(0,"invalid existing value %x (type %x) for %s",
		v,b,key);
    }
    else {
      if(f!=(KDS_SERIAL|KDS_REUSE))
	errka(KDSE_SYMDUP,"serial:key already present:");
      else return intleave(v);
    }
  }
  kaStep("<%x>.%s received UID %i",target,key,v);

  sign("making the binding");
  if (f==(KDS_SERIAL_REQUEST|KDS_OBJECT)) 
    kdsMakeBinding(key,val.i,KDS_OBJECT,&b);
  else
    kdsMakeBinding(key,v,KDS_SERIAL,&b);


  if  (f==(KDS_SERIAL_REQUEST|KDS_OBJECT)) {
    if (target->oracle && target->oracle->setid) {
      sign("checking object validity with %s",target->oracle->_class);
      if (!target->oracle->setid(target->oracle, val.ptr, v)) 
	errka(0,"KDSserial: registration of %x rejected by %s",
	      v,target->oracle->_class);
    }
  }


  sign("try to add it...");
  if (!vsetAdd(target->store,&b)) errsign(KDSE_SYMDUP,"cannot add");


  if (serializer->reverse) {
    kdsReverseBinding rb={v,key,{set:target}};
    if  (f==(KDS_SERIAL_REQUEST|KDS_OBJECT)) {
	rb.holder.raw|=KDS_OBJECT;
    }
    sign("new serial made, insert reverse-index entry in %x\n",
	 serializer->reverse);
    if (vsetAdd(serializer->reverse,&rb)) return intleave(v);
    else errsign(KDSE_SYMDUP,"cannot add reversed binding");
  }
  return intleave(v);
}

//------------------------------------------------------------------------
//! creates a new subset and registers it. 
/*! Handles the creation of the reverse index and the linking to a common
 *  serializer if needed. Note that setting KDS_HAS_REVERSE_INDEX for a 
 *  subset of a tree using the KDS_COMMON_SERIALS option is ignored.
 *  If the target namer has the KDS_COMMON_SERIALS flag sets, every subset
 *  we create on it automatically inherit that option. The reverse tree is
 *  hosted by the root of the COMMON tree.
 *
 *  In case of registration failure, the subset is destroyed.
 *///---------------------------------------------------------------------
static kStatus _createSubset(kdsNamer *target, char *key, kdsValue val)
{
  kdsBinding b;
  kdsNamer *built;
  kdsNamerFlags ctorflags=val.i&0xff;

  enter(DBKDS|DBSTORE|DBSUB,"kds::Register(subset)");

  if (target->flags & KDS_COMMON_SERIALS)
    ctorflags&=(~KDS_HAS_REVERSE_INDEX);

  built=kdsNamerNew(target->dom,ctorflags,val.i>>8);
  if (!built) return intleave(FAIL);

  else if (target->flags & KDS_COMMON_SERIALS) {
    built->flags|=KDS_COMMON_SERIALS;
    built->serializer=target->serializer;
  }

  sign("%x\n",built);
  sign("making the binding");
  kdsMakeBinding(key,(dword)built,KDS_SET,&b);

  sign("try to add it...");
  if (vsetAdd(target->store,&b)) {
    sign("built subset %x\n");
    built->parent=target;
    built->name=key;
  } else {
    sign("killing namer %x\n",built);
    kdsNamerKill(built);
    seterrno(KDSE_SYMDUP);
    built=NULL;
  }
  
  return intleave((dword)built);
}
 
//! handles the commands targetted to a KDS_OBJECT rather than to KDS_SET.
/*! possible commands are :
 *  - <path-to-object>$ : call object.toString()
 *  - <path-to-object>.<item> : call object.getItem()
 */
static dword _objectLookup(kdsRecognizer* oracle, kdsObject obj,
			   char *action, byte* type) 
{
  sign("OBJECT detected ... let's see what to do about it.\n");
  if (!action) return (dword)obj;

  anykey();
  switch(*action) {
  case 0:
    sign("just returning the object handler\n");
    *type=KDS_OBJECT;
    return (dword) obj;
  case '$':
    sign("calling toString()\n");
    if (oracle && oracle->tostring) {
      *type=KDS_ATOMIC|KDSA_ALPHA;
      return (dword) oracle->tostring(oracle,obj);
    } else {
      *type=KDS_INVALID;
      return (dword) "<toString() not supported>";
    }
    break;
  case '!':
    log(KLOG_WARNING,0,"kds ! operator not supported by lookup");
    break;
  case '.':
    sign("calling lookup()\n");
    if (oracle && oracle->lookup) 
      return oracle->lookup(oracle, obj, action+1, type);
    else 
      kaStep("missing oracle to handle lookup %x:%s",obj,action);
    break;
  }
  *type=KDS_INVALID;
  return 0;
}

#define KOLIST_ITEM_TYPE char*
//! builds the path between 'from' and 'to' by following parent links.
/*! This function is used when a COMMON_SERIAL is reverse-looked up. 
 *  \todo : find out who's calling it :)
 *  The long name is created in the glocal string buffer (see kdsObjects
 *  and koLib.string), which should be long enough (or the returned name
 *  will be truncated).
 */
static void _createLongName(kdsNamer *from, kdsNamer *to)
{
  kdsNamer *n;
  koList *path=NULL,*wk;
  kStringBuffer *sb=sCurrent();
  enter(DBSUB|DBKDS,"kds::ReverseLookup(createlongname)");

  sign("walking path\n");
  for (n=to;n && n!=from;n=n->parent){
    sign("<%x>",n);
    path=lCons(n->name,path);
    if (!(n->flags&KDS_COMMON_SERIALS)) break;
  }

  sign("copying to buffer");
  for (wk=path; wk; wk=lCdr(wk))
    sAppend(sb,lCar(wk));
  lDiscard(path);
  leave();
}
