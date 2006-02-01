/*!*********************************************************************
 **      Naming System                                                **
 **-------------------------------------------------------------------**
 ** Functions that let us use a SET (btree, hash table, ...) to store **
 ** bindings between symbolic names (strings) and values with a hierar**
 ** chy possibility (you can define subsets and give path to them     **
 **-------------------------------------------------------------------**
 ** Initial Release: Pype - 14.11.00 -                                **
 ** Last Change: Pype - 24.11.00 - Added the "kdsUpdate" method       **
 **   Pype - 17.05.01 - Common Serials                                **
 **   Pype - 24.11.01 - Adding the recognizer field in the kdsNamer   **
 ** 01.05.02 - namer now have its own name and parent in its structure**
 ***********************************************************************/

#ifndef __NAMING_H
#define __NAMING_H
#define __VIRTUAL_SETS__
#include <koLib/sets.h>
#ifdef __CLICKER__
#include <sys/tracking.h>
#include <sys/kalloc.h>
#endif

extern struct kdsDomain kdsMain;

#define KDS_BINDINGS_NUMBER 20
#define KDS_BINDINGS_BITS 2
#define __KDS_COMMON_SERIALIZER__

//! Flags for typing the binding (what type is the value?)
typedef enum kdsBindingFlag {
  KDS_CONSTANT=8,           //!< the value cannot be modified
  KDS_TYPEMASK=7,
  KDS_ATOMIC=4,             //!< the value is an atomic type (int, ...)
  KDS_INVALID=0,
  KDS_OBJECT=1,             //!< the value is an OBJECT reference
  KDS_SET=2,                //!< the value is a subset
  KDS_SERIAL=3,             //!< the value is some serial number ...

  /** these values are not kept in the binding and are useful only 
   *  when calling kdsRegister
   */
  KDS_SERIAL_REQUEST=16,    //!< generate a serial number for an object.
  KDS_REUSE=32,             //!< don't fail if the object already exist
  /*!< when KDS_SERIAL|KDS_REUSE is given to kdsRegister(), the call
   *   will not fail in case of an existent key: it will return the 
   *   already-registered value.
   */

  /** these values are not stored in the binding and are only meaningful
   *  when returning the result of a lookup
   */
  KDS_REMOTE=64,           //!< the value is in another storage
  KDS_NOLOCAL=32,  //!< a remote value cannot be imported. (no local storage)
  /*!< this should be distinguished from KDS_REMOTE|KDS_INVALID which says
   *   the target namer is in another domain *and* there was no such key in that domain
   */
} kdsBindingFlag;

//! tells sub-types for ATOMIC values
typedef enum kdsAtomsTags {
  KDSA_POINTER=0,           //!< pointer to unknown-structured
  KDSA_INT=1,               //!< integer (32 bits)
  KDSA_ALPHA=2,             //!< pointer to a characters string
  KDSA_RAW=3,               //!< pointer to a raw datastructure
} kdsAtomsTags;

//! possible types for a value in KDS.
typedef union {
  unsigned int i;          //!< KDS_ATOMIC|KDSA_INT ou KDS_SERIAL
  struct kdsNamer *set;    //!< KDS_SET
  char *str;               //!< KDS_ATOMIC|KDSA_ALPHA
  void *obj;               //!< KDS_OBJECT
  void *ptr;               //!< KDS_ATOMIC|KDSA_POINTER
} kdsValue;

/**********************************************************
** shortcuts for fast types definitions when registering **
**********************************************************/

#define KRAW_MAGIC_TAG mk_kid32('K','R','A','W')

#define KRAW(x) KDS_ATOMIC|KDSA_RAW,(kdsValue){ptr:(void*)x-8}
#define KINT(x) KDS_ATOMIC|KDSA_POINTER,(kdsValue){i:x}
#define KSTR(x) KDS_ATOMIC|KDSA_ALPHA,(kdsValue){str:x}
#define KPTR(x) KDS_ATOMIC|KDSA_POINTER,(kdsValue){ptr:x}
#define KSET(x) KDS_SET,(kdsValue){set:x}
#define KMKSET(flags, sizehint) KDS_SET,(kdsValue){i:(sizehint<<8)|((flags)&0xff)}
#define KOBJ(x) KDS_OBJECT,(kdsValue){ptr:x}
#define KSERIAL() KDS_SERIAL,(kdsValue){}
#define kdsNil (kdsValue){i:0}

//! define a key for a binding (the symbolic name)
/*! we use a hash function on each name we get and store the result
 * as a 24-bits with the key. This gives better results when comparing
 * keys while most of the time, we only need to check hash values (ints)
 * instead of strcmp() the whole names
 */
typedef struct kdsKey{
  unsigned int kdsFlags:4; //!< stores flags (value type)
  unsigned int hostFlags:4;//!< available bits for the set
  unsigned int hash:24;    //!< used to store the "hashed" value of the name
  char *full;              //!< full-sized name (longer to compare)
} kdsKey;

//! structure of a binding (linking a name to a value)
typedef struct kdsBinding{
  struct kdsKey key;            //!< the symbolic name
  kdsValue value;               //!< the stored value
} kdsBinding;


//! structure for an entry in the reverse index (for rLookup).
typedef struct kdsReverseBinding{
  dword value;
#ifdef __OLD_REVERSED_BINDING__
  kdsKey key;
#else
  char *fullkey;
  union {
    dword raw; //! watch out! bits & bytes here
    struct kdsNamer *set;
  } holder;
  /*! in addition to the pointer to kdsNamer, this dword also holds a status
   * bit KDS_OBJECT telling whether the key is referring to an SERIALIZED 
   * OBJECT or a SERIAL number. We can do this safely because we know namers
   * will always have an address that is multiple of 8 (lostzone granularity
   * - blocman header size).
   */
#endif
} kdsReverseBinding;

//-----------------------------------------------------------------------------
//! encoding of access rights for user-level progs.
/*! it also defines the flags for kdsNamer options (like the presence of a
 *  reverse index, ...)
 *///--------------------------------------------------------------------------
typedef enum kdsNamerFlags {
  KDS_USRNONE=0,        //!< no access to user level
  KDS_USRREAD=1,        //!< access granted for reading.
  KDS_USRMODIFY=2,      //!< access granted for reading and updating
  KDS_USRMANAGE=3,      //!< access granted for reading, updating and (un)registering
  KDS_ACCESSMASK=3,

  KDS_HAS_REVERSE_INDEX=4, //!< do we have a reverse (value->key) index?
  KDS_COMMON_SERIALS=8,    //!< Single "SERIALS" manager for all subsets
  KDS_WRAPPED=0x20,        //!< this kdsNamer is just a wrapper.
  KDS_MOUNTED=0x40,
  KDS_UNIFORM=0x80         //!< All objects have the same structure
  /*!< this is implied if you register an Objects Recognizer... */
} kdsNamerFlags;

typedef unsigned kdsSerial;

#define kdsGetGlobalType(pnamer) ((pnamer->flags & 0x70)>>4)


//! structure of the bindings-registerer (the Namer)
typedef struct kdsNamer {
  char *name; //!< identifier of this namer in 
  struct kdsNamer *parent; //!< namer we're attached to.
  struct kdsDomain *dom;  //!< the domain this namer belongs to.
  kdsNamerFlags flags;    //!< namer options and access rights
  vset_object *store;          //!< which is the main (name->value) set
  vset_object *reverse;        //!< the reverse (serial->name) set if any
  kdsSerial serial;             //!< highest SERIAL registered
  kdsSerial max_serial;         //!< the high-bound for serials.
  struct kdsNamer* serializer; //!< which namer does handle serial numbers?
  /*!< If you build a subset from a namer that has KDS_COMMON_SERIALS flag,
   *   then this field is set to the first set that defined COMMON_SERIALS
   *   and you automatically inherit the COMMON_SERIAL property.
   *   Else, this.serializer == this
   */
  struct kdsRecognizer* oracle;
} kdsNamer;

typedef union kdsWrapped {
  struct kdsNamer namer;
  struct {
    char *name;
    void *reserved0;        //!< the 'parent' field is invalid for wrappers
    struct kdsDomain *dom;  
    kdsNamerFlags flags;
    unsigned reference;     //!< the reference for remote/oracle.
    union kOperation *attach;     //!< the operation that created the wrapper.
    unsigned nbitems;
  } wrapper;
} kdsWrapped;

#ifdef __CLICKER__
static inline unsigned kdsCountItems(kdsNamer* n) {
  if (n->flags&KDS_WRAPPED) {
    kdsWrapped *w=(kdsWrapped*)n;
    return w->wrapper.nbitems;
  } else {
    return n->store->items;
  }
}

static inline kdsNamer* kdsCaptureWrapper(kdsNamer* n) {
  if (n->flags&KDS_WRAPPED) {
    kdsWrapped *w=(kdsWrapped*)n;
    w->wrapper.attach->d.fct=NULL;
    w->wrapper.attach=NULL;
  }
  return n;
}

static inline void kdsReleaseWrapper(kdsNamer* n) {
  if (n->flags&KDS_WRAPPED) {
    kfree(n);
  }
}
#endif

//------------------------------------------------------------------------
//! characters defining the end of a path item.
/*! for now, we just use '.' and ':'
 *  '.' separates components of a path : "abc.xyz" means "xyz" in the namer
 *      identified by "abc" like for directories in a filesystem.
 *
 *  '*' used to skip the "leaf" part when doing a reverse search
 *      in KDS2.0, it will be able to return a enumeration of held items
 *      if you use it in a "direct" lookup.
 * 	ex: kdsLookup("system.modules.*");
 *          kdsRLookup("koLib.*",my_class_id);
 *
 *  ':' separation between an interface name and a method name.
 *
 *  '?' will be used to register an object recognizer on a set.
 *      kdsRegister("system.modules.?",modules_recognizer);
 *
 *  '$' apply the built-in "toString" method on an object.
 *      ex: kdsLookup("system.modules.microkernel$");
 *
 *  '!' in KDS2.0, apply a specific method to an object
 *	ex: kdsRegister("system.modules.debug!remove",<args>);
 *
 *  '@' in KDS2.0, used to create a Wrapper around a given object.
 *
 *  '#' in KDS2.0, used to set up a specific reverse set on a subset.
 *///---------------------------------------------------------------------
#define KDS_STOPCHARS ".$%*:?!@#"

//! characters allowed in names (plus A->Z and a->z)
#define KDS_VALIDCHARS "0123456789-_&"

#ifndef __MODULE__
kdsNamer* kdsFindPath(kdsNamer *from, char *path, char **terminal, int user);
kStatus kdsRegister(kdsNamer *n, char *path, kdsBindingFlag f, kdsValue val);
kdsValue kdsLookup(kdsNamer *n, char *path, byte *type);
char* kdsRLookup(kdsNamer *n, char *path,int uid, byte *type);
kStatus kdsUpdate(kdsNamer *n, char *path, kdsValue val);
kStatus kdsUnregister(kdsNamer *n, char *path);
kdsNamer* kdsNamerNew(struct kdsDomain* dom, kdsNamerFlags rights, int hintsize);
char *kdsIntern(struct kdsDomain*, char *ext);
char* kdsValidate(struct kdsDomain*, char *i);
void kdsDiscard(struct kdsDomain*, char* i);
#endif
#endif

#ifndef __MODULE__
void *kdsDoCheck(char *path);
#endif

#define kdsCheck(_ptr,place) if (!_ptr) _ptr=kdsDoCheck(place)
