# 1 "usertest.c"
 
 









 
# 1 "../../../head/api/kernel.api" 1
 



 
 

 
 
 
 


 
 
 

 
 
 
 

 
 


 

 
 
 







 
 





 
 
 



 
 

 
 
 

 
 

 
 





 
 





 
 

 
 


 
 
 






 
 




 
 



 
 
 
 


 
 










 
 
 




 
 
 
 




 
 
 
 
 




 
 
 
 

 
 
 
 





 
 
 
 

 
 
 



 
 
 















 
 
 

 
 
 
 

 

 
 
 
 

 
 




 
 
 

 
 

 
 
 
 






 
 


# 13 "usertest.c" 2

# 1 "../../../head/api/process.api" 1
# 14 "usertest.c" 2


# 1 "../../../head/sys/global.h" 1
 













 
 
 




 


 



 


 








 


typedef unsigned int dword;
typedef unsigned short int word;
typedef unsigned char byte;
typedef unsigned long ulong;
typedef unsigned short ushort;

# 1 "../../../head/sys/memops.h" 1
 






















static void memcpy(void* dest,const void* src, int  n);
static void memset(void* dest,int c,int n);
static void* memscan(const void* src,int c,int n);
static int strlen(const char *s);





extern void *code32a__5ksyms;




 


 
static __inline__ dword peek(word sel,void *off)
{
  dword ret;
  asm("push %%es;mov %1,%%es;"
      "mov %%es:(%2),%0;"
      "pop %%es":"=r"(ret):"g"(sel),"r"(off));
  return ret;
}

static __inline__ void poke(word sel, void *off, dword v)
{
  asm("push %%es; mov %0,%%es;"
      "mov %2,%%es:(%1);"
      "pop %%es": :"g"(sel),"r"(off),"r"(v));
}

static __inline__ word fseg(word sel)
{
  word ret;
  asm ("mov %%fs,%0":"=g"(ret));
  asm volatile("mov %0,%%fs": :"mr"(sel));
  return ret;
}

static __inline__ void fpoke(void *off,dword v)
{
  asm("mov %0,%%fs:(%1)": :"r"(v),"r"(off));
}

 
__inline__ void memcpy(void* dest,const void* src, int  n)
{
  asm volatile ("cld;rep;movsb":
		:"D"(dest),"S"(src),"c"(n));
  asm ("": : :"%ecx","%edi","%esi");
}

 
__inline__ void memset(void* dest,int c,int n)
{
  asm volatile("cld;rep;stosb":
	       :"D"(dest),"c"(n),"a"(c));
  asm("": : :"%edi","%ecx");
}

__inline__ void* memscan(const void* src,int c,int n)
{
  void *ret;
  asm volatile("cld;repnz;scasb"
	       :"=D"(ret)
	       :"0"(src),"a"(c),"c"(n));
  return ret;
}

static
__inline__ word currsegment()
{
  word ret;
  asm volatile("mov %%ds,%0":"=a" (ret));
  return ret;
}

static
__inline__ word currtable()
{
  word ret;
  asm volatile("sldt %0":"=a" (ret));
  return ret;
}


# 131 "../../../head/sys/memops.h"


__inline__ int strlen(const char *s)
{
  return ((int)memscan(s,0,65536 )-(int)s)-1;
}

# 50 "../../../head/sys/global.h" 2

# 1 "../../../head/sys/ktypes.h" 1
 
 












typedef int kStatus;




 
typedef struct kversion{
  byte major;  
  byte minor;  
} version;
 


 
 

typedef union kid32 {
  char name[4];  
  dword id;  
} kid32;
 

 


# 61 "../../../head/sys/ktypes.h"

typedef enum ksymClasses {
  SO_NONE,SO_DATA,SO_OBJECT,SO_CLASS
} ksymClass;

 
typedef struct farptr {
  dword off;
  word segment;
} farptr;

 
typedef struct kInitSlot {
  char *modname;             
  int priority;              
  kStatus (*init)(int id);   
   

  kStatus (*check)();        
   

} kInitSlot;

enum modInitPriority {
  INIT_ASM=0,
  INIT_CORE=1,
  INIT_MEM=2,
  INIT_MISC=3,
  INIT_USES=4,
  INIT_MODS=8,
  INIT_STAGE1=0x10,
  INIT_STAGE2=0x20,
  INIT_STAGE3=0x30,
  INIT_STAGE4=0x40,
  INIT_STAGE5=0x50,
  INIT_STAGE6=0x60,
  INIT_STAGE7=0x70,
  INIT_STAGE8=0x80,
  INIT_STAGE9=0x90,
  INIT_STAGEa=0xa0,
  INIT_STAGEb=0xb0,
  INIT_STAGEc=0xc0,
  INIT_STAGEd=0xd0,
  INIT_STAGEe=0xe0,
  INIT_STAGEf=0xf0,
  INIT_STAGEMASK=0xf0,
  INIT_AFTER=256
};



# 51 "../../../head/sys/global.h" 2

# 1 "../../../head/sys/debug.h" 1
 















 
 
 



 
 
enum debugmasks 
{ 
  DBMAIN=1,    
  DBINIT=1,
  DBSUB=2,     
  DBFILE=4,    
  DBMISC=8,    
  DBINT=16,    
  DBMEM=32,    
  DBKDS=64,    
  DBSTORE=128, 
  DBPROC=256,  
  DBNFO=512,   
  DBPAGING=1024,  
  DBSCALL=2048,  
  DBSYNC=4096,  
  DBALLOC=8192,  
};



 

extern int mask__Q25ksyms5debug ;     
extern int level__Q25ksyms5debug ;     
extern int pid__Q25ksyms5debug ;     
extern int DbTop;     
extern int stack__Q25ksyms5debug [];   
extern char * names__Q25ksyms5debug []; 
# 62 "../../../head/sys/debug.h"

# 85 "../../../head/sys/debug.h"




 
 
 



void enter__5ksyms (int mask, char *name);
void leave__5ksyms ();
void dump_array(int nb,void *pos,char type);
void sign__5ksyms (char *s,...);
void anykey__5ksyms (void);
int  intleave__5ksyms (int r);


# 117 "../../../head/sys/debug.h"









void fatal__5ksyms (char *cause);
void error__5ksyms (char *cause);


# 52 "../../../head/sys/global.h" 2

# 1 "../../../head/sys/error.h" 1
 




















# 1 "../../../head/glocals.h" 1




 
 



struct userResolver {
  word selector;  
  dword USSoffset; 
};


# 1 "../../../head/koLib/bitfield.h" 1
 













 







 
static __inline__
int setGetBits(dword array[],int fieldpos,int fieldwidth)
{
  return (array[fieldpos/ (sizeof(dword)*8) ]>>(fieldpos% (sizeof(dword)*8) )) &
    ((1<<fieldwidth)-1);
}
 
static __inline__
void setSetBits(dword array[],int fieldpos,int fieldwidth,int value)
{
   
  int i=fieldpos/ (sizeof(dword)*8) ;
  int o=fieldpos% (sizeof(dword)*8) ;

  array[i]&=
      ~(((1<<fieldwidth)-1) << o);
  array[i]|=
      ( (value & ( (1<<fieldwidth) -1) ) << o);
}


static __inline__
int bitGet(dword array[],int bitpos) 
{
  register byte r;
  asm volatile("bt %1,(%2); setb %0":"=r"(r):"r"(bitpos),"r"(array));
  return r;
}

static inline
int bitSet(dword array[],int bitpos,int v)
{
  if (v)
    asm volatile("bts %0,(%1)"::"r"(bitpos),"r"(array));
  else
    asm volatile("btr %0,(%1)"::"r"(bitpos),"r"(array));
}

static inline
int bitTestAndSet(dword array[],int bitpos)
{
  register byte r;
  asm volatile("bts %1,(%2); setb %0":"=r"(r):"r"(bitpos),"r"(array));
  return r;
}



# 16 "../../../head/glocals.h" 2



 



typedef struct sysGlocals {
  struct kThread *thread;        
  struct kDispatcher *dispatch;  
  struct pgSpace *space;         
  char *dsp_buffer;              
  int dsp_ptr;                   
  int _DbTop;
  struct userResolver *userSegments;  
  struct kStringBuffer *kdsToString;  

   
  struct kSemaphore *pending_ops; 
  int pending_ops_count;
   
  dword pending_ops_mask[( 256 * 1 )/ (sizeof(dword)*8)  + ((( 256 * 1 )% (sizeof(dword)*8) )!=0) ];

} sysGlocals;

 




typedef struct kGlocals {
  int __errno;  
   
} kGlocals;

 
 


struct kGlocalsPointers {
  struct sysGlocals *__sys;  
  struct kGlocals *__gloc;   
  dword __stackAlign;        
};

static __inline__ struct sysGlocals *getSysGlocals()
{
  struct sysGlocals *sg;

  asm  ("xor %%ecx,%%ecx; mov %%ss,%%cx;"
	       "lsl %%ecx,%%eax;"
	       "mov -11(%%eax),%0":"=r"(sg): :"eax","ecx");



  return sg;
}

static __inline__ kGlocals *getGlocals()
{
  kGlocals *g;

   
  asm  ("xor %%ecx,%%ecx; mov %%ss,%%cx;"
	       "lsl %%ecx,%%eax;"
	       "mov -7(%%eax),%0":"=r"(g): :"eax","ecx");



  return g;
}



# 22 "../../../head/sys/error.h" 2


 
 


typedef enum kErrlevel {
  KLOG_PANIC=0,     
  KLOG_SEVERE,      
  KLOG_SECURITY,    
  KLOG_ERROR,       
  KLOG_WARNING,     
  KLOG_LOG,         
  KLOG_DEBUG,       
} kErrlevel;

typedef enum kError {
   
  KERR_UNKNOWN=-1,
  KERR_OK=0,    
  KERR_NOMEM,   
  KERR_NOENT,   
  KERR_PARAM,   
  KERR_NOBLOCK, 
  KERR_DENIED,  
  KERR_MCODE,   
  KERR_STARVE,  
  KERR_FORMAT,  
   
  KERR_SYMDUP=16,  
  KERR_SYMREG,  
  KERR_SYMMISS,  
   
  KERR_MODUNKNOWN=32,  
   
  KERR_KDS=48,  
   
  KERR_GDTREQ=64,  
  KERR_LOCK,
   
  KERR_PROC=96,
} kError;




# 89 "../../../head/sys/error.h"



static __inline__
 
kError geterrno()
{
  return (kError) getGlocals()->__errno;
}

 
static __inline__
void seterrno(kError x)
{
  getGlocals()->__errno=x;
} 


 
 







 



 
 


void log__5ksyms (kErrlevel lvl, kError code,char *format,...);


 


# 53 "../../../head/sys/global.h" 2




# 16 "usertest.c" 2

# 1 "../../../head/sys/kvars.h" 1
 







extern int interrupting;
extern int unlocked;
extern int pid__Q25ksyms5debug ;
extern int skiplevel;
extern int uptime__6system ;
extern int pgNbFaults;
extern int initLevel;
extern int pgActivated;
extern int cpuCount__Q312services$var3sys9scheduler ;



# 17 "usertest.c" 2

# 1 "../../../head/file/program.h" 1
 






# 1 "../../../head/file/sfs.h" 1
 








 


 
 
 




 
typedef ulong sfs_offset;
 
typedef ulong sfs_magic;
 
typedef ulong sfs_ptr;


 
typedef struct sfsHeader {
  sfs_magic magic;            
  ulong lsize;            
  ulong alloc;            
  sfs_offset entry;            
} sfsHeader;

typedef struct sfsFileImage{
  struct sfsImageClass* _class;
  int filesize;
  void *buffer;  
} sfsFileImage;

 
typedef struct sfsImageClass {
  int (*read)(sfsFileImage * img, sfs_offset start, ulong size, void *to);
  int (*write)(sfsFileImage * img, sfs_offset start, ulong size, void *from);
  int (*close)(sfsFileImage *img);
} sfsImageClass;








 
 






typedef struct kfileMsg {
  char *name;
  void *mapped;
  int size;
} kfileMsg;



# 8 "../../../head/file/program.h" 2





 
 

typedef struct prog_header {
  struct sfsHeader sfs;   
   


  version version;  
  sfs_ptr base;  
} prog_header;

enum prog_entry_type{
  PROG_END,  
  PROG_MEMOBJ,  
  PROG_LOAD,  
  PROG_THREAD,  
};

struct prog_entry_thread {
  sfs_offset template_name;
  sfs_ptr entry_point;
  byte namelen;
};

 
 


struct prog_entry_load {
  sfs_offset start;
  ulong size;
  sfs_ptr target;
};

 
 



struct prog_entry_memobj {
  kid32 _class;  
  sfs_offset params;  
  sfs_ptr target;  



};

struct prog_entry_end {};

union prog_entry_data {
  struct prog_entry_end end;
  struct prog_entry_memobj mo;
  struct prog_entry_load load;
  struct prog_entry_thread thread;
};    

 
typedef struct prog_entry {
  enum prog_entry_type type;
  union prog_entry_data data;
} prog_entry;








# 18 "usertest.c" 2

# 1 "../../../head/mem/prog.h" 1
 












# 1 "../../../head/mem/memobj.h" 1
 




















# 1 "../../../head/sys/mutex.h" 1
 
 



 








 
 



typedef struct ke_mutex {
  byte mutex;  
  byte level;  
  word task;  
} ke_mutex;


 
 

static __inline__ byte kTestAndSet(byte *b)
{
  byte ret;
  asm volatile("movb $1,%0;xchgb %0,%1":
	       "=a" (ret) :
	       "m" (*b));
  return ret;
}




 
void kLock(ke_mutex *m);
 
void kLockA(ke_mutex *m);
 
void kUnlock(ke_mutex *m);

 
 




 
typedef struct kMutex{
 
  byte lock;
  byte state;
 
} kMutex;

 
 













 
 
 
















# 22 "../../../head/mem/memobj.h" 2

# 1 "../../../head/koLib/sets.h" 1
 










typedef struct set_object set_object;





typedef enum setFlags{
  SET_REFS=0,            
  SET_COPY=1,            
  SET_FIND_N_MAP=2,      
  SET_SORTED=4,          
  SET_CALLER_ALLOC=8,    
  SET_BACKWARD=16,       
  SET_HASFLAGS=32,       
  SET_XCTOR=64,
  SET_READONLY=128,      
} setFlags;

typedef union setKey{
  char *huge;
  char tiny[4];
  dword id;
} setKey;

typedef struct setBinding{
  setKey keys;
  void *item;
} setBinding;

 
 
 

typedef int (comparer)(void*,void*);

typedef struct set_object* (set_constructor)(set_object *, int , comparer*);
typedef void (set_destructor)(set_object*);
typedef kStatus (set_addMethod)(set_object *me,void *item,void *key);
typedef kStatus (set_delMethod)(set_object *me,void *key);
typedef void* (set_findMethod)(set_object *me,void *key);
typedef struct setcursor_object* (set_mapMethod)(set_object *me);



 
 
 

 
typedef struct set_class{
  int id;                
  set_object* (*ctor)(int isize, int ksize,int (*cmp)(void *k1, void *k2));
  void (*dtor)(struct set_object *me);

  setFlags flag;         
  set_addMethod *add;
  set_delMethod *del;
  set_findMethod *find;
  set_mapMethod *map;

} set_class;


 

# 85 "../../../head/koLib/sets.h"



 





 
 
 
struct set_object{
  set_class *_class;       



  word itemsize;         
  word keysize;          
  int (*compare)(void *key1, void *key2);
  struct setcursor_object *cursors;  
};

 
# 117 "../../../head/koLib/sets.h"

























typedef struct set_object * (xset_constructor)(int, int, comparer*, void*);
typedef kStatus (xset_addMethod)(set_object  *me,void *item);
typedef kStatus (xset_delMethod)(set_object  *me,void *key);
typedef kStatus (xset_findMethod)(set_object  *me,void *key,void* target);
typedef struct setcursor_object* (xset_mapMethod)(set_object *me);
typedef kStatus (xset_updateMethod)(set_object  *me,void *item);

 
 
 

 
typedef struct xset_class{
  int id;                
  set_object* (*ctor)(int isize, int ksize,int (*cmp)(void *k1, void *k2));
  void (*dtor)(struct set_object *me);
  
  setFlags flag;         
  
  xset_addMethod *add;
  xset_delMethod *del;
  xset_findMethod *find;
  xset_mapMethod *map;

  set_object * (*xctor)(int isize, int ksize, int (*cmp)(void *k1, void *k2),
			void *init);
  xset_updateMethod *update;

} xset_class;




# 185 "../../../head/koLib/sets.h"


# 195 "../../../head/koLib/sets.h"

 
 
 
typedef struct vset_class {
  xset_class *_class;      
  void *initparams;       
  dword maxitems;         
  struct vset_class *next;  
} vset_class;

typedef struct vset_object {
  xset_class *active;     
  set_object  *set;       
  dword items;            
  vset_class *vclass;     
  int (*nextsize)(int currsize);  
} vset_object;


void vset_addClass(vset_class **vclass, vset_class *it);
vset_object *vsetCtor(vset_class *vclass,dword minsize,
		      int (*nextsize)(int currsize),
		      int isize, int ksize, int (*cmp)(void *k1, void* k2));
void vsetDtor(vset_object *me);
void vsetConvert(vset_object *me);
void vsetInit(vset_object *me, vset_class *vclass,dword minsize, 
	      int (*nextsize)(int currsize),
	      int isize, int ksize, int (*cmp)(void *k1, void* k2));

static __inline__ 
kStatus vsetAdd(vset_object *vs,void *rec)
{
  kStatus s;
  
  if (s=vs->active->add(vs->set,rec)) 
    vs->items++;
  if (vs->items > vs->vclass->maxitems)
    vsetConvert(vs);
  return s;
}

static __inline__
kStatus vsetDel(vset_object *vs,void *key)
{
  kStatus s;
  if (s=vs->active->del(vs->set,key)) vs->items--;
  return s;
}

static __inline__
kStatus vsetFind(vset_object *vs, void* key, void* target)
{
  return vs->active->find(vs->set,key,target);
}

static __inline__
kStatus vsetUpdate(vset_object *vs, void* item)
{
  return vs->active->update(vs->set,item);
}

static __inline__
struct setcursor_object  *vsetMap(vset_object *vs)
{
  return vs->active->map(vs->set);
}

static __inline__
void vsetUninit(vset_object *me)
{
  me->active->dtor(me->set);
}



 
 



comparer word__Q25koLib7compare ;
comparer int__Q25koLib7compare ;
comparer string__Q25koLib7compare ;
comparer byte__Q25koLib7compare ;



# 23 "../../../head/mem/memobj.h" 2

# 1 "../../../head/koLib/setavl.h" 1
 














extern struct avl_class avl__Q25koLib3set ;
extern struct setcursor_class setcAvlClass;







typedef struct avlNode avlNode;
typedef struct avl_object avl_object;
typedef struct setcursor_object avlcursor_object;

 
typedef struct avl_class {
  int id;  avl_object* (*ctor)(int isize, int ksize,int (*cmp)(void *k1, void *k2)); void (*dtor)(struct  avl_object *me); setFlags flag; kStatus (*add)( avl_object *me,void *item,void *key); kStatus (*del)( avl_object *me,void *key); void * (*find)( avl_object *me,void *key); struct  avlcursor_object*  (*map)( avl_object *me) ;
} avl_class;

 
struct avl_object {
   avl_class *_class; word itemsize; word keysize; int (*compare)(void *key1, void *key2);  avlcursor_object *cursors ;
  avlNode *root;      
  avlNode *lastSeek;  
};

 
typedef enum setAvlFlags {
  AVL_BALANCED = 0,      
  AVL_HEAVYLEFT = 1,     
  AVL_HEAVYRIGHT = 2,    
  AVL_BALSTATUS = 3,     
  AVL_TOLEFT = 0,        
  AVL_TORIGHT = 4,       
  AVL_DIR=4              
} setAvlFlags;

# 1 "../../../head/koLib/avlnode.h" 1



 
struct avlNode{
  struct avlNode *son[2];   
  struct avlNode *up;       
  word nbrefs;       
  char bal;          
  char flags;        
  char data[0];             
};


# 52 "../../../head/koLib/setavl.h" 2


typedef avl_object avlTree;
typedef avlcursor_object avlCursor;


typedef kStatus(avl_delMethod)(avl_object*,void*);
typedef struct avlcursor_object* (avl_mapMethod)(avl_object*);

# 77 "../../../head/koLib/setavl.h"












# 24 "../../../head/mem/memobj.h" 2

# 1 "../../../head/mem/momsg.h" 1
 












 
typedef enum moMessageCode {
  MOMSG_VOID=0x00000000,     
  MOMSG_COMMAND=0x40000000,  
  MOMSG_QUERY=0x80000000,    
  MOMSG_ERROR=0xC0000000     
} moMessageCode;

 
typedef struct moMessage {
  moMessageCode code;        
  void* io;                  
} moMessage;

enum moMessageError {
  MOERR_PRESENT,             
  MOERR_PAGE,                
  MOERR_PROTECTED,           
  MOERR_NOWRITE,             
  MOERRCOUNT
};

enum moMessageCommand {
  MOCMD_ZEROPAGE,    
  MOCMD_COPYPAGE,    
  MOCMD_CLONE,       
  MOCMD_IMPORT,      
  MOCMD_CLEANUP,     
   
  MOCMD_TERMINATE,   
  MOCMDCOUNT
};

enum moMessageQuery {
  MOQRY_NBOBJECTS,           
  MOQRY_PRIVILEGE,           
  MOQRY_NBALIAS,             
  MOQRYCOUNT
};

 


 






 
struct moCloneMessage {
  union pgEntry *direntry;  
  struct pgTableNfo *nfoentry;  
  struct pgSpace *space;  
  int copymode;
};



# 25 "../../../head/mem/memobj.h" 2


typedef enum moClassFlags{
  MO_NORMAL=0,    
  MO_HOSTED=1,	  
  MO_KERNEL=2,    
  MO_TYPEMASK=3,

  MO_DELEGATEZERO=0,  
  MO_HANDLEZERO=4,    

  MO_DELEGATECOPY=0,  
  MO_HANDLECOPY=8,    
  MO_CLONE_MASK=48,   
  MO_CLONE_CUSTOM=0,  
  MO_CLONE_SHARE=16,  
  MO_CLONE_COPY=32,   
  MO_CLONE_NEVER=48,   

  MO_HANDLETERMINATE=64,   
   



  MO_DELEGATETERMINATE=0,  
   




  MO_HANDLE_CLASSIMPORT=128,  
   





  MO_DELEGATE_CLASSCLONING=0,
} moClassFlags;

 
 


typedef struct moAlias {
  word selector;          
  word table;             
  struct moAlias *next;
} moAlias;

 
typedef struct moObject {
  avlNode ptrs;       
  void *base;                
  dword size;                
  void *controller;          
  moAlias *alist;            
} moObject;

 
 


typedef struct moKey {
  void *base;
  dword size;
} moKey;

typedef struct moClass moClass;

 
 
 


 


 
typedef moObject* (moNew)(moClass* _class, void *params);    
 
typedef kStatus (moKill)(moClass *_class, moObject *it);     
 
typedef kStatus (moFind)(moClass *_class, void *addr, moObject **res);   
 
typedef kStatus (moHandler)(moClass *_class, moObject *it,moMessage msg);

 
struct moClass {
  avlNode ptrs;          
  kid32 id;              
  version ver;           
  word flags;            
  
  moNew *new;            
  moKill *kill;          
  moFind *find;          
  moHandler *handler;    

  kMutex lock;
  avlTree objects;       
  int ipsize;  
  int refcounts;  
   





  void *vtable;          
};



int moCompare__5ksyms (void *key1, void* key2);
void moSetKey(void *dst, void *key);
moClass* moCloneClass__5ksyms (moClass *mc);








 
 
 


 









static inline kStatus moAddObject(moClass *_class,moObject *object)
{
  kStatus ok;
  { dword __flags; asm volatile("pushf;cli;pop %0":"=g"(__flags)) ;
  ok= avl__Q25koLib3set .add (&(_class->objects),object,(void*)0L );
  asm volatile("push %0;popf"::"g"(__flags)); } ;
  return ok;
}

static inline moObject* moDelObject(moClass *_class,moObject *me)
{
  moKey *k=(moKey*)&(me->base);
  moObject *ret;
  { dword __flags; asm volatile("pushf;cli;pop %0":"=g"(__flags)) ;
  ret=(moObject *)avl__Q25koLib3set .del (&(_class->objects),k);
  asm volatile("push %0;popf"::"g"(__flags)); } ;
  return ret;
}

static inline moObject *moFindObject(moClass *_class, moKey *key)
{
  moObject *m;
  { dword __flags; asm volatile("pushf;cli;pop %0":"=g"(__flags)) ;
  m=(moObject*)avl__Q25koLib3set .find (&(_class->objects),key);
  asm volatile("push %0;popf"::"g"(__flags)); } ;
  return m;
}


kStatus moRegisterClass__5ksyms (moClass *me);
moClass * moFindClass__5ksyms (int id);








# 14 "../../../head/mem/prog.h" 2

# 1 "../../../head/sys/kalloc.h" 1
 







 

 


 
 
 

 
typedef enum kmemProp {
  KMEM_USED=1,
  KMEM_USER=2,       
  KMEM_KERNEL=4,     
  KMEM_ANY=6,
  KMEM_ALIGNED=8,    
  KMEM_TRUEALN=16,   
  KMEM_BUFFER=32,    
  KMEM_PINNED=64,    
  KMEM_KDS=128,      
} kmemProp;


typedef void* (kmem_allocFct)(void* man,int size,...);
typedef void (kmem_freeFct)(void* man,void* ptr);

 
typedef struct kmemManInfo {
  char *name;             
  dword lo,hi;            
  void *manager;          
  kmem_allocFct *alloc;   
  kmem_freeFct *free;     
} kmemManInfo;

typedef struct kmemBlocHeader {
  kid32 magic;
  int size;
} kmemBlocHeader;

 
 
 


void* kalloc__5ksyms (kmemProp p,int size);
void* kealloc__5ksyms (kmemProp p,int size,int extra);
kStatus kfree__5ksyms (void *ptr);
kStatus kmRegister__5ksyms (char *name,kmemProp p, void* base, dword size, void* manager,
		   kmem_allocFct *alloc, kmem_freeFct *free);
kmemManInfo *kmFindA(void* addr);
kmemManInfo *kmFindP(kmemProp p);
void kmSetFull__5ksyms (void *man,int full);


# 15 "../../../head/mem/prog.h" 2



 
typedef struct progInit {
  int csize;  
  int wsize;  
  int asize;  
  int psize;  
  dword base;  
  word ldt;      
  byte dpl;     
  byte flags;   
} progInit;

 
 
 

 
typedef struct progController {
  moObject *mo;
  word codesel,datasel;
  int codeend;  
   


  int limit;  
  struct pgCluster* work;  
   


  struct progExtensions *ext;  
} progController;

struct progExtensions{
};


# 19 "usertest.c" 2

 
# 1 "../../../head/mem/pager2.h" 1


 




# 1 "../../../head/sys/kds.h" 1
 















# 1 "../../../head/koLib/rwshare.h" 1


# 1 "../../../head/koLib/share.h" 1
 
 

 













 
typedef struct kSemaphore{
  struct kMutex lock;  
  int count;           
  struct kThread *waiters;    
} kSemaphore;



 



void wait__Q35koLib5share10kSemaphore (kSemaphore *s);
kStatus try__Q35koLib5share10kSemaphore (kSemaphore *s);
void signal__Q35koLib5share10kSemaphore (kSemaphore *s);
kSemaphore* CTOR__Q35koLib5share10kSemaphore (int count);
void DTOR__Q35koLib5share10kSemaphore (kSemaphore *me);





 
struct kMsg {
  int code;    
  void *data[3];  
};

 
typedef enum kmsgMode{
  KMSG_LOCKWRITER,   
  KMSG_DROPTAIL,     
  KMSG_DROPNLOG,     
} kmsgMode;


 
 




typedef struct kQueue {
  struct kMutex lock;   
  kSemaphore *msg;      
  kSemaphore *left;     
  struct kMsg *dat;  
  int readnext;      
  int writenext;     
  int places;        
  kmsgMode mode;     

  int xsize;
  void *xbase;

} kQueue;



kQueue* CTOR__Q35koLib5share6kQueue (int places, void *xbase, int size);
void DTOR__Q35koLib5share6kQueue (kQueue *q);
void get__Q35koLib5share6kQueue (kQueue *q,struct kMsg *target, void* xitem);
void put__Q35koLib5share6kQueue (kQueue *q,struct kMsg *message, void* xitem);









typedef struct kSemaphore kMonitor;
 
struct kmonCondition {
  kSemaphore *sem;
  int cnt;
};
typedef struct kmonCondition kmonCondition;

 
 
 

struct rwStatus{
  struct rwshare_class *_class;
  kMonitor *mon;                
  kmonCondition okread;         
  kmonCondition okwrite;        
  int readers;                  
  int writing;                  
};

struct rwshare_class {
  void (*readProlog)(struct rwStatus *rws);
  void (*readEpilog)(struct rwStatus *rws);
  void (*writeProlog)(struct rwStatus *rws);
  void (*writeEpilog)(struct rwStatus *rws);
  void (*init)(struct rwStatus *rws);
};



# 3 "../../../head/koLib/rwshare.h" 2


typedef struct rwStatus kRWshare;








# 17 "../../../head/sys/kds.h" 2


# 1 "../../../head/sys/naming.h" 1
 






















 
typedef enum kdsBindingFlag {
  KDS_CONSTANT=8,            
  KDS_TYPEMASK=7,
  KDS_ATOMIC=4,              
  KDS_INVALID=0,
  KDS_OBJECT=1,              
  KDS_SET=2,                 
  KDS_SERIAL=3,              
  KDS_SERIAL_REQUEST=16,     
} kdsBindingFlag;

 
typedef enum kdsAtomsTags {
  KDSA_POINTER=0,            
  KDSA_INT=1,                
  KDSA_ALPHA=2,              
} kdsAtomsTags;

 
typedef union {
  unsigned int i;           
  struct kdsNamer *set;     
  char *str;                
  void *obj;                
  void *ptr;                
} kdsValue;

 










 
 




typedef struct kdsKey{
  unsigned int kdsFlags:4;  
  unsigned int hostFlags:4; 
  unsigned int hash:24;     
  char *full;               
} kdsKey;

 
typedef struct kdsBinding{
  struct kdsKey key;             
  kdsValue value;                
} kdsBinding;


typedef struct kdsReverseBinding{
  dword value;



  char *fullkey;
  union {
    dword raw;  
    struct kdsNamer *set;
  } holder;
   






} kdsReverseBinding;

 
 
 

 
typedef enum kdsNamerFlags {
  KDS_USRNONE=0,         
  KDS_USRREAD=1,         
  KDS_USRMODIFY=2,       
  KDS_USRMANAGE=3,       
  KDS_ACCESSMASK=3,

  KDS_HAS_REVERSE_INDEX=4,  
  KDS_COMMON_SERIALS=8,     
  KDS_UNIFORM=0x80          
   
} kdsNamerFlags;



 
typedef struct kdsNamer {
  char *name;  
  struct kdsNamer *parent;  
  kdsNamerFlags flags;     
  vset_object *store;           
  vset_object *reverse;         
  int serial;              
  struct kdsNamer* serializer;  
   




  struct kdsRecognizer* oracle;
} kdsNamer;


 
 
 























 


 



kdsNamer* findpath__Q25ksyms3kds (kdsNamer *from, char *path, char **terminal, int user);
kStatus register__Q25ksyms3kds (kdsNamer *n, char *path, kdsBindingFlag f, kdsValue val);
kdsValue lookup__Q25ksyms3kds (kdsNamer *n, char *path, byte *type);
char* rlookup__Q25ksyms3kds (kdsNamer *n, char *path,int uid, byte *type);
kStatus update__Q25ksyms3kds (kdsNamer *n, char *path, kdsValue val);
kStatus unregister__Q25ksyms3kds (kdsNamer *n, char *path);

char * intern__Q25ksyms3kds (char *ext);
char* validate__Q25ksyms3kds (char *i);
void discard__Q25ksyms3kds (char*i);




void *kdsDoCheck(char *path);




# 19 "../../../head/sys/kds.h" 2

# 1 "../../../head/koLib/list.h" 1



# 1 "../../../head/mem/cellman.h" 1
 















# 1 "../../../head/sys/krefs.h" 1
 












 
 




typedef struct kRefTable {
  int nb;           
  int free;         
  int **data;        
} kRefTable;




 
 


static __inline__
kStatus krtCheck(kRefTable *t,int *x)
{
  return ((*x < t->nb) && t->data[*x]==x);
}


kStatus CTOR__Q35koLib4misc9kRefTable (kRefTable *me);
void DTOR__Q35koLib4misc9kRefTable (kRefTable *me);
int register__Q35koLib4misc9kRefTable (kRefTable *me,int *addr);
void unregister__Q35koLib4misc9kRefTable (kRefTable *me,int *addr);

# 17 "../../../head/mem/cellman.h" 2


extern moClass cmClass;

typedef struct cmBlocHead cmBlocHead;
typedef struct cmControl cmControl;

 
 
 


 
 
 


 
typedef struct cmInit {
  kmemProp ctrlp;   
  kmemProp blocp;   
  int cellsize;     
  int blocsize;     
  int threshold;    

  cmBlocHead *(*get)(cmControl *me);  
  void (*give)(cmControl *me,cmBlocHead *bloc);  
  void (*kill)(cmControl *me,cmBlocHead *bloc);  
} cmInit;



 
 
 



 
struct cmBlocPolicy {
  cmBlocHead *(*get)(cmControl *me);             
  void (*give)(cmControl *me,cmBlocHead *bloc);  
  void (*kill)(cmControl *me,cmBlocHead *bloc);  

  int size;            
  int cells;          
  cmBlocHead *list;  
  cmBlocHead *pool;   
};


 
 



struct cmControl {
  moObject *mo;       
  void* (*new)(cmControl *me);  
  void (*free)(cmControl *me,void*);  
  struct cmBlocPolicy bloc;  

  int cellsize;       
  kmemProp prop;      
  kRefTable auth;     
  int threshold;      

};


 
 
 
 
 


typedef struct cmCell {
  struct cmCell *next;
} cmCell;

 
 



struct cmBlocHead {
  dword id;         
   


  cmBlocHead *prev, *next;  
   


  cmCell *cells;  
  int nbcell;  
  kid32 magic;    
  char data[0];  
};


 
 
 

moObject *cellManNew(moClass *_class,cmInit *p);
kStatus cellManKill(moClass *_class,moObject *me);
kStatus cellManFind(moClass *_class,void *addr,moObject **res);
kStatus cellManHnd(moClass *_class,moObject *it,moMessage msg);

# 4 "../../../head/koLib/list.h" 2


typedef struct koList{
  struct koList *next;
  void *data;
} koList;


extern struct cmControl *kolistCellProvider;


 
static __inline__
koList *lCons(void *item, koList* l)
{
  koList *me=kolistCellProvider->new(kolistCellProvider);
  me->next=l;
  me->data=item;
  return me;
}

 
static __inline__
void lDiscard(koList *l)
{
  koList *t;
  for (;l;l=t) {
    t=l->next;
    kolistCellProvider->free(kolistCellProvider,l);
  }
}

static __inline__
int lLength(koList *l)
{
  int i;
  for (i=0;l;l=l->next,i++);
  return i;
}

 
 

static __inline__
koList *lRemove(koList *l,void *item)
{
   
}


 

 




# 20 "../../../head/sys/kds.h" 2








 



 


typedef struct kdsImplement kdsImplement;
typedef struct kdsInterface kdsInterface;
typedef struct kdsService kdsService;
typedef struct kdsServer kdsServer;
typedef struct kdsPolicy kdsPolicy;
typedef struct kdsMethod kdsMethod;
typedef struct kdsClient kdsClient;
typedef struct kdsModule kdsModule;
typedef struct kdsMessage kdsMessage;

 
 
 


 
typedef int (kdsProcPtr)(void *sdata,void *msg);
typedef void (kdsActivityCallback)(kdsImplement*,...);

 
typedef enum kdsShare{
  KDSS_NONE,       
  KDSS_GETREAD,    
  KDSS_RELEASEREAD,  
  KDSS_GETWRITE,   
  KDSS_RELEASEWRITE  
} kdsShare;

# 1 "../../../head/sys/kdsdef.h" 1
 
 






 
 


typedef struct kdefMethod {
  union {
    char *name;   
    byte no;      
  } id;  
   



  kdsProcPtr *proc;  
} kdefMethod;

 
 


typedef struct kdefImplement {
  union {
    char *name;          
    kdsInterface *ptr;   
  } interface;   
   


  int nbmethods;  
   


  kdefMethod methods[0 ];  
   


} kdefImplement;


typedef kStatus (kdefInit)();
typedef void (kdefActivity)(kdsImplement *);

 
 


typedef struct kdefServer {
  union {
    char *name;          
    kdsServer *ptr;
  } id;                  
  union {
    char *name;
    kdsService *ptr;
  } service;             
  void *private;         
  kStatus(*open)();  

  kStatus(*close)();  

  kStatus(*respawn)();  
  kdsActivityCallback *wk;   
  kdsActivityCallback *slp;  
  kdefImplement *imps;  
   



  char *queue_name;  
   



  struct kQueue **queue_target;  
  char *thread_name;  
   




  struct kThread **thread_target;

} kdefServer;

   
   


typedef struct kdefInterface {
  char *name;  
  char *extends;  
  char* methods[0 ];  
} kdefInterface;

   
   

typedef struct kdefService {
  char *name;  
  char *policy;  
   


  int nbitf;  
   


  kdefInterface interfaces[0 ];  
} kdefService;

   
typedef enum kdefSymbolType {
  KDSX_END,      
  KDSX_SYMBOL,   
  KDSX_GROUP,    
  KDSX_ENDGROUP, 
   
  KDSX_IMPORT,   
  KDSX_SYMPORT,  
   

  KDSX_COMMANDMASK=7,  
  KDSX_TYPEMASK=3840,  
} kdefSymbolType;

   


   
typedef struct kdefSyms{
  kdefSymbolType type;  
  char *name;  
  void *value;  
} kdefSyms;


 
   
typedef struct kdefClient{
  char *service;  
  char *interface;  
  kdsClient **target;  
  char *names[0];  
   



} kdefClient;





 
 

typedef struct kdefModule {
  char magic[4];  
  kdefService *svc; 
  kdefSyms *syms;
  kdefServer *srv;
  kdefClient *clients;
  kStatus (*init)();  
  kStatus (*reset)();  
  kdefSyms *autosyms;  
} kdefModule;


 
typedef enum kdefLoadingStage {
  KMOD_STAGE_BOOT,  
  KMOD_STAGE_NORMAL,  
  KMOD_STAGE_AUTO,  
  KMOD_STAGE_UNLOAD,  
} kdefLoadingStage;
# 63 "../../../head/sys/kds.h" 2



 



 
struct kdsService { 
  char *name;             
  vset_object interfaces; 
  koList *servers;        
  kdsPolicy *policy;      
};

 
struct kdsServer {
  char *name;             
  kdsModule *from;        
  void *sdata;            
  kdsService *svc;        
  kStatus (*open)();      
  kStatus (*close)();     
  kStatus (*respawn)();   
  kdsActivityCallback *sleep;   
   


  kdsActivityCallback *wakeup;  
   


  koList *implements;     
};

 
typedef enum kdsIstatus {
  KDS_IEMPTY,     
  KDS_IBUILDING,  
  KDS_IREADY,     
  KDS_IMANAGE     
} kdsIstatus;

 
struct kdsInterface {
  kRWshare sharer;         
  kdsIstatus stat;         
  byte nbmethods;          
  kdsService *svc;         
  kdsInterface *extends;   
  vset_object methods;     
  koList *implist;         
};

 
typedef kdsImplement* (kdspSendMsg)(koList *ilist, void *msg, int nb);
 
typedef koList* (kdspInsert)(koList *ilist, kdsImplement *item);
 
typedef koList* (kdspRemove)(koList *ilist, kdsImplement *item);
 
typedef kdsImplement* (kdspSelect)(koList *ilist);

 
struct kdsPolicy {
  kdspSendMsg *send;  
  kdspInsert *insert; 
  kdspRemove *remove; 
  kdspSelect *select; 
};

 
struct kdsMethod {       
  unsigned int no:8;     
  unsigned int hash:24;  
  char *name;            
};


 
struct kdsImplement {
  kdsServer *server;         
  kdsInterface *itf;         
  kdsClient *clients;        

  struct kQueue *messages;   

  kdsProcPtr *methods[0];    
   


};

 
typedef enum kdsClientStatus {
  KDSC_BUILDING,     
  KDSC_OK,           
  KDSC_UPDATE,       
   



} kdsClientStatus;


 
 
 

 
struct kdsClient {
  kdsClient *next;    
  kdsClientStatus stat;  
  kdsImplement *imp;  
  kdsInterface *itf;  
  char **names;       
   
  kdsProcPtr **methods;  
};

 



 
typedef enum kdsError {
  KDSE_OK,            
  KDSE_METHODSCOUNT=48,  
  KDSE_BADMETHOD,     
  KDSE_BUILD,         
  KDSE_SYNTAX,        
  KDSE_NOENT,         
  KDSE_NOMETHOD,      
  KDSE_REJECTED,      
  KDSE_NOTREADY,      
  KDSE_NOSERVER,      
  KDSE_ACCESS,        
  KDSE_NOPATH,        
  KDSE_SYMDUP,        
  KDSE_CONST,         
  KDSE_NOIMP,         
  KDSE_BADTYPE,       
} kdsError;

struct kdsExchange{};  
 

struct kdsMessage {
  byte len;   
  struct kdsExchange from;  
  byte data[0];      
};

 
 



struct kdsModule {
  char *name;    
  void *base;    
  int size;
  short int level;     
  byte type;      
  kStatus (*reset)();  
  koList *clients;     
  koList *servers;     

  koList *depends;  
  int refcount;  
  char *filename;  


  koList *threads;  
  koList *queues;  

};

 



 
kdsInterface* kdsInterfaceCtor(int nbMethods, kdsInterface *extends);
void kdsInterfaceDtor(kdsInterface *me);
int kdsGetMethod(kdsInterface *itf, char *method);
int kdsAddMethod(kdsInterface *itf, char *method);
kStatus kdsAddImplement(kdsInterface *itf,kdsImplement *imp);
kStatus kdsDelImplement(kdsInterface *itf, kdsImplement *imp);


 
kdsImplement *kdsImplementCtor(kdsInterface *itf,int nb, kdefMethod mth[]);
void kdsImplementDtor(kdsImplement *me);
void kdsRegisterClient(kdsImplement *me, kdsClient *client);
void unregisterClient__Q25ksyms3kds (kdsClient *me);

 
kdsClient* kdsClientCtor(kdsInterface *itf, char *names[], kdsProcPtr *ptr[]);
void kdsClientDtor(kdsClient *me);
kdsError invoque__Q25ksyms3kds (kdsClient *me, int no, void *m);
kStatus kdsClientRefresh(kdsClient *me);
kdsError lock__Q25ksyms3kds (kdsClient *me);
void unlock__Q25ksyms3kds (kdsClient *me);

 
kdsServer* kdsServerCtor(char *name, kdsModule *from, void *sdata,
			 kStatus(*open)(),kStatus(*close)(),
			 kStatus(*respawn)(),
			 kdsActivityCallback *wk,kdsActivityCallback *slp);
void kdsServerDtor(kdsServer *me);
void kdsServerProvides(kdsServer* svr, kdsImplement *imp);

 
kdsService *kdsSvcCtor(char *path, kdsPolicy *p) ;
kStatus kdsAddInterface(kdsService *svc, char *name, kdsInterface *itf);
kdsInterface* kdsGetInterface(kdsService *svc, char *name, kdsShare mode);
kStatus kdsAddServer(kdsService *svc, kdsServer *me, kdefImplement implementations[],struct kQueue *msgqueue);
void kdsRemoveServer(kdsService* me, char* server);
kdsError send__Q25ksyms3kds (kdsService *svc, char *code, void *msg);
kdsClient * addClient__Q25ksyms3kds (kdsService *svc,char *interface,char **names,
			kdsProcPtr **tbl);






# 8 "../../../head/mem/pager2.h" 2






# 1 "../../../head/mem/paging.h" 1







# 1 "../../../head/x86/paging.h" 1
 




















 







 
typedef struct IA_pte {
  int flags:9;
  int avl:3;
  unsigned int frame_addr:20;
} IA_pte;

 
 



typedef enum IA_pteFlags {
  PG_PRESENT=1,     
  PG_WRITABLE=2,    
  PG_USER=4,        
  PG_ACCESSED=32,   
  PG_DIRTY=64,      






  PG_AVL0=512,PG_AVL1=1024,PG_AVL2=2048,
} IA_pteFlags;

 
 



typedef enum pteFlags {
  PG_FREE=2,        
  PG_HEAD=4,        
  PG_TAIL=8,        
  PG_DISK=4,        
  PG_ZERO=8,        
} pteFlags;

 
typedef enum pteMagn {
  PG_4K=12,PG_8K,PG_16K,PG_32K,PG_64K,PG_128K,
  PG_256K,PG_512K,PG_1M,PG_2M,PG_4M,PG_HUGE=32,
} pteMagn;


 
 


typedef struct pteZoneExtra {
  unsigned int flags:4;  
  unsigned int size:12;   
  unsigned int bigger:11;  
} pteZoneExtra;

 
 
 

 
typedef struct pteZoneHeader {
  unsigned int flags:4;  
  unsigned int next:10;  
  unsigned int prev:10;  
  unsigned int magn:7;   
  int classhead:1;  
  pteZoneExtra extra[0];  
} pteZoneHeader;



 
 


typedef struct pteZoneTail {
  unsigned int flags:4;
  unsigned int head:10;   
  unsigned int sametable:1;   
  unsigned int table:10;   
} pteZoneTail;

 
typedef union pgEntry {
  IA_pte ia;        
  pteZoneHeader h; 
  pteZoneExtra x;  
  pteZoneTail t;   
  dword raw;          
} pgEntry;

 
 



static __inline__
void pgFlushTlbs()
{
  asm volatile("push %eax;mov %cr3,%eax;mov %eax,%cr3;pop %eax");
}


 
 

static __inline__
void pgFlushOneTlb(void *m)
{
  asm volatile("invlpg %0"::"m" (m));
}

 







static __inline__
 
dword pgGetPageFaultAddress()
{
  dword ret;
  asm volatile("mov %%cr2,%0":"=r"(ret));
  return ret;
}

static __inline__
 
dword pgGetDirectoryAddress()
{
  dword ret;
  asm volatile("mov %%cr3,%0":"=r"(ret));
  return ret;
}

static __inline__
void pgSetDirectoryAddress(dword pdbr)
{
  asm volatile("mov %0,%%cr3"::"r"(pdbr));
}

 
 
 















# 8 "../../../head/mem/paging.h" 2




# 1 "../../../head/sys/thread.h" 1
 












# 1 "../../../head/x86/tss.h" 1
 













typedef unsigned int bit;

 
typedef union ia32Selector {
  struct {
    unsigned int rpl:2;  
    unsigned int ti:1;   
    unsigned int index:13;  
    int:16;  
  } ia;  
  word raw;  
} ia32Selector;


 
typedef enum ia32Flags {
  IA32_INITFLAGS=2,      
  IA32_CARRY=1,
  IA32_PARITY=4,
  IA32_AUXILIARY=0x10,
  IA32_ZERO=0x40,
  IA32_SIGN=0x80,
  IA32_TRAP=0x100,       
  IA32_INTERRUPT=0x200,  
  IA32_DIRRECTION=0x400,
  IA32_OVERFLOW=0x800,
  IA32_IOPL=0x3000,
  IA32_NESTED=0x4000,    
  IA32_RESUME=0x10000,  
  IA32_V86=0x20000       
} ia32Flags;



typedef struct ia32Regs {
  dword eax, ecx, edx, ebx;
  dword esp, ebp, esi, edi;
} ia32Regs;
    
typedef struct ia32Tss {
  ia32Selector back;   
  dword esp0;          
   



  ia32Selector ss0;  
  dword esp1;
  ia32Selector ss1;
  dword esp2;
  ia32Selector ss2;
  dword cr3;           
  dword eip;           
  ia32Flags eflags:32;
  ia32Regs regs;
  
  ia32Selector es;
  ia32Selector cs;
  ia32Selector ss;   
  ia32Selector ds;
  ia32Selector fs;
  ia32Selector gs;
  ia32Selector ldt;

  bit T:1;int:15;
  word iobase;
  byte extends[0];
} ia32Tss;



 
 


typedef struct kCpuCtx {
  dword esp;  
  ia32Selector ss;  
  dword esp0;  
  ia32Selector ss0;
} kCpuCtx;

 



static __inline__ word kSaveCpuCtx(kCpuCtx *ctx, ia32Tss *tss)
{
  ctx->esp0=tss->esp0;
  ctx->ss0=tss->ss0;
}

 



static __inline__ word kRestoreCpuCtx(ia32Tss *tss, kCpuCtx *ctx)
{
  tss->esp0=ctx->esp0;
  tss->ss0=ctx->ss0;
  tss->ss=ctx->ss;
  tss->regs.esp=ctx->esp;
}






static __inline__ word kCurrentTask()
{
  word ret;
  asm volatile("str %0":"=r" (ret));
  return ret;
}

static __inline__ void kUseTrashTask()
{
  word trash=0x40;
  asm volatile("ltr %0"::"r"(trash));

}


# 14 "../../../head/sys/thread.h" 2







# 1 "../../../head/sys/process.h" 1
 














typedef struct kProcess kProcess;

 
 


typedef enum kProcFlags {
  KPROC_KERNAL=0,  
  KPROC_SERVER,    
  KPROC_USER,      
  KPROC_BUGGY,     
  KPROC_LEVEL=3,
  KPROC_DONTKEEPZOMBIES=4,  
} kProcFlags;

 
typedef enum kProcState {
  KPROC_BUILDING='b',   
  KPROC_RUNNING='R',    
  KPROC_SUSPENDED='s',  
  KPROC_KILLED='x',     
   



  KPROC_ZOMBIE='z',     
} kProcState;

 
 

typedef kStatus (procKillLastChanceFct)(struct kProcess *proc);

typedef struct arch_CpuState {
  struct ia32Tss *ptr;
  word sel;
} arch_CpuState;


 
 





struct kProcess {
  int pid;                   
  char progname[16];         
  kMutex lock;               
  kProcFlags flags;          
  kProcState stat;           
  struct pgSpace *space;     
  word defData,defCode;      
  word ldt;                  

  word tid_counter;          
  struct arch_CpuState* cpuState;  
   




  int nbthreads;             

  struct avl_object *threads;  
   


  struct kProcess *parent;        
  struct kresSegment *resources;  
  struct kThread *zombies;        
  struct pgCluster *userSpace;    

  struct avl_object *events;      

  procKillLastChanceFct *lastchance;
};


 
 



struct kProcessClass {
  kProcFlags flags;
  int ldt_size;       
  int kres_size;      
  int max_threads;    
  int tss_extension;  
};



void procNewThread(kProcess *proc,struct kThread *thread);
kStatus procRemoveThread(kProcess *proc, word tss, byte self);
struct kThread *procFindThread(kProcess *proc, word tss);

 
enum procManagerMessages{
  PROC_NEWPROCESS=1,   
  PROC_KILLPROCESS,  
  PROC_KILLTHREAD,   
  PROC_MESSAGE=255,  
  PROC_SIGNALWHENDONE=256,  
  PROC_EXTRAFLAGS=0xffff0000,
};




typedef kStatus (pmJob)(struct kMsg *job);

extern kQueue *procManagerJobList;



enum procErrors {
  PERR_NOPID=KERR_PROC,  
  PERR_BADPID,  
};

struct pcontext {
  kProcess *pnfoptr;
  kProcess pnfo;
};

extern struct kProcess sysProcess__5ksyms ;


# 21 "../../../head/sys/thread.h" 2







typedef enum kThreadState {
  KT_BUILDING,  
  KT_READY,     
  KT_RUNNING,   
  KT_SLEEP,     
  KT_ZOMBIE,    
   


  KT_STATEMASK=7,  
  KT_NOEVENT=0,   
  KT_PENDINGEVENT=8,  
  KT_PROCESSINGEVENT=16,  
  KT_EVENTMASK=24,
  KT_KILLING=128,  
   




  KT_TSSOWNER=256,  
} kThreadState;

 
typedef word threadID_t;

 
 



typedef kStatus (ktResumer)(void*,struct kThread*);



 
 
 







 
typedef struct kThread {
   
   

  struct avlNode _avl_pointers; 



  threadID_t id;  
   





   
  int pid;                      
  kProcess *pnfo;               
  struct kGlocals *glocals;     
  struct sysGlocals *sg;        
   
  struct moObject *ustack;    
  struct moObject *sstack;    
  ia32Tss *ptrTss;            
  word stack;     


   



  kCpuCtx cpuState;            
  word TSS_ID;                




   
  int quantum;    		 
  struct kThread *prev, *next;   
  kThreadState stat;		 
  void *waitItem;		 
  ktResumer *resume;             
  int shield;			 
  struct kDispatcher *dispatch;  


   
  struct eRequest *e_incoming;  
  struct kThread *e_prev, *e_next;
  struct ePending *e_pending;  
  byte e_level;  
  kMutex e_lock;  

} kThread;


 
 


typedef enum ktFlags {
  KT_NONE,
  KT_DATA=1,           
  KT_CODE=2,           
  KT_STACK=4,          
  KT_STACKSIZE=8,      
  KT_GLOCALSIZE=16,    
  KT_LEVEL=32,         
  KT_STACKMINSIZE=64,  
  KT_MAKECPUSTATE=128, 
} ktFlags;

 
 

typedef struct ktInit {
   

  word datasel,codesel;   
   


  struct moObject *stack;  
   



  int stacksize;  
   




  int minsize;  
   






 
  int glocalsize;  
   




  byte level;  
} ktInit;


enum kThreadError {
  KTE_CODE=KERR_PROC,   
  KTE_TSS,              
};



extern struct kdsClient* SchedulerClient;

void farCall(dword offset, word segment);
kThread * create__Q25ksyms6thread (kProcess *pnfo,void *entry,
		      ktFlags present, ktInit *params);
void shield__Q25ksyms6thread ();
void unshield__Q25ksyms6thread ();
kStatus kill__Q25ksyms6thread (threadID_t id);


enum scheduler_methods{
  S_ACTIVATE=1,S_SUSPEND,S_RESCHED
};




typedef void (threadEntryPoint)();
typedef kThread *(threadCtor)(threadEntryPoint *entry);










# 12 "../../../head/mem/paging.h" 2





typedef struct pgSpace pgSpace;
 


 
typedef struct pgTableNfo {
  moClass *moClass;  
  ushort free;       
  ushort single;     
} pgTableNfo;
  
 
typedef struct pgTable {
  pgSpace *space;  
  ushort idx;      
  ushort free;     
  ushort single;   
  pgEntry *datas;  
} pgTable;
  

 
struct pgSpace {

  struct avlNode pointers;

  ulong pdbr_copy;   
  pgEntry *directory;  
  pgEntry *FirstTable;  
  pgEntry *LastTable;  
  ushort nextFree;     
  ushort ltNextFree;   
  pgTableNfo *infos;   
  struct avl_object *moClasses;
};

typedef struct pgSwapNfo {
  word from,to;
  dword inmask,inflags,outmask,outflags;
} pgSwapNfo;



kStatus pgFreeTable(pgSpace *s,int entry);
int pgNewTable(pgSpace *s,moClass *clss);
kStatus pgMapTable(pgSpace *s, int idx, pgTable *t);
void pgUnmapTable(pgTable *p);
dword pgGetZone(pgTable* tbl, int size);
kStatus pgFreeZone(pgTable *tbl, dword idx, int size);



static __inline__ pgSpace *pgCurrSpace()
{
  sysGlocals *sg=getSysGlocals();
  return sg->space;
}

static __inline__ void pgSwitchSpace(pgSpace* news)
{
  sysGlocals *sg=getSysGlocals();
  sg->space=news;
  pgSetDirectoryAddress(news->pdbr_copy);
  sg->thread->ptrTss->cr3=news->pdbr_copy;
}


static __inline__ 
void pgCopyZone(pgTable *dst, int didx, pgTable *src, int sidx, int nb)
{
  memcpy(&(dst->datas[didx]),&(src->datas[sidx]),nb*sizeof(pgEntry));
}

static __inline__
void pgSwapFlags(pgTable *tbl, pgSwapNfo *nfo)
{
  int i;
  for (i=nfo->from;i<nfo->to;i++) {
    if ((tbl->datas[i].raw & nfo->inmask)==nfo->inflags)
      tbl->datas[i].raw=(tbl->datas[i].raw & nfo->outmask) | nfo->outflags;
  }
}

static __inline__
struct moClass* pgGetMoClass(dword x)
{
  pgSpace *s=pgCurrSpace();
  return s->infos[x>>22].moClass;
}

static __inline__ moClass* moWhichClass(moObject *me)
{
  return pgGetMoClass((dword)me->base);
}


 
struct pgClusterEntry {
  struct pgClusterEntry *next;  
  word index;   
  word big;    
};

enum pgClusterMode{
  PGC_AUTOEXPAND=0,  
  PGC_FIXEDREGION=1, 
  PGCLUSTER_PREFS=6,   
  PGCLUSTER_NORMAL=0,  
  PGCLUSTER_BOTTOM=2,  
  PGCLUSTER_TOP=4,  
  PGCLUSTER_USERLEVEL=16,  
};
 
 







typedef struct pgCluster {
  enum pgClusterMode mode;   
  struct pgClusterEntry *first;  
  struct pgClusterEntry *pool;   
  struct moClass *_class;  
  int nbtables;  
} pgCluster;


typedef kStatus (pgExtraHandlerType)(struct moClass*, pgEntry *,void*);
typedef void (pgReleaseFrameType)(dword);
typedef dword (pgGetFrameType)();
extern pgExtraHandlerType *pgExtrahandler;


# 14 "../../../head/mem/pager2.h" 2


 
 
struct pgFVMsg {
  int nb;   
  union {
    dword first;  
    koList *all;  
  } pages;
  dword logical;  
};

 
struct pgCNMsg {
  struct pgCluster *cluster;
  struct moClass *_class;
};

 
struct pgCGMsg {
  struct pgCluster *cluster;
  dword base;
  int size;
};

 
struct pgCRMsg {
  struct pgCluster *cluster;
  struct moClass *moClass;
  dword base;
  dword size;
};

# 62 "../../../head/mem/pager2.h"




enum pgSpaceCopyMode {
  PG_CLEANSPACE,
  PG_CLONESPACE,
  PG_SERVERSPACE,
};

typedef kStatus (processInitType)(struct kMsg*);

 
 
struct pgSNMsg {
  enum pgSpaceCopyMode copyMode;  
  processInitType *init;          
};

 
 



struct pgSKMsg {
  struct kProcess *process;
  procKillLastChanceFct *lastchance;
  int pid;
};

 
struct pgASMsg {
  dword key;  
  struct pgSpace* descriptor;  
};

extern kStatus (*pgDiscardTable)(union pgEntry*,struct pgTableNfo*);
extern kStatus (*pgCopyTable)(union pgEntry*,struct pgTableNfo*);
extern kStatus (*pgVirtualCopyTable)(union pgEntry*,struct pgTableNfo*);







extern kdsClient *clusterClient;

static inline pgCluster* pgClusterNew(moClass *cls)
{
  struct pgCNMsg m={_class:cls};
  if (invoque__Q25ksyms3kds (clusterClient,1,&m)==KDSE_OK) return m.cluster;
  else return (void*)0L ;
}

static inline void pgClusterKill(pgCluster *cl)
{
  struct pgCNMsg m={cluster:cl};
  invoque__Q25ksyms3kds (clusterClient,2,&m);
}

static inline dword pgClusterGet(pgCluster *cl, int size)
{
  struct pgCGMsg m={cluster:cl,size:size};
  if (invoque__Q25ksyms3kds (clusterClient,3,&m)==KDSE_OK) return m.base;
  else return 0;
}

static inline void pgClusterFree(pgCluster *cl, dword base, int size)
{
  struct pgCGMsg m={cluster:cl, base:base, size:size};
  invoque__Q25ksyms3kds (clusterClient,4,&m);
}

static inline kStatus pgClusterRegion(pgCluster *cl, dword b, int s)
{
  struct pgCGMsg m={cluster:cl, base:b, size:s};
  return (invoque__Q25ksyms3kds (clusterClient,5,&m)==KDSE_OK);
}

static inline kStatus pgClusterSetMode(pgCluster *cl, int mode)
{
  struct pgCGMsg m={cluster:cl, size:mode};
  return (invoque__Q25ksyms3kds (clusterClient,6,&m)==KDSE_OK);
}



  
 
extern pgTable FrameViewer;
 
 


extern struct kdsClient* frameViewerClient;

 
 

static inline dword pgMap(int n, dword first)
{
  struct pgFVMsg m={nb:n, pages:{first:first}};
  if (invoque__Q25ksyms3kds (frameViewerClient,1,&m)==KERR_OK)
    return m.logical;
  else return 0;
}



 
 


static inline void pgUnmap(int n,dword logical)
{
  struct pgFVMsg m={nb:n,logical:logical};
  invoque__Q25ksyms3kds (frameViewerClient,2,&m);
}






extern kdsClient *spaceClient;

static inline void spaceCtor(enum pgSpaceCopyMode md,processInitType *init)
{
  struct pgSNMsg m={copyMode:md, init:init};
  invoque__Q25ksyms3kds (spaceClient,1,&m);
};

static inline pgSpace* spaceSearch(dword pdbr)
{
  struct pgASMsg m={key:pdbr};
  
  if (invoque__Q25ksyms3kds (spaceClient,3,&m)==KDSE_OK) return m.descriptor;
  else return (void*)0L ;
}



# 21 "usertest.c" 2

# 1 "../../../head/syscall.h" 1






static inline syscall0 (word rid,word mid  ) { dword ret; 
  asm volatile("int $0x31":"=a"(ret):"0"( rid +(( mid )<<16)) );
return ret;} 

static inline syscall1 (word rid,word mid ,dword p1 ) { dword ret; 
  asm volatile("int $0x31":"=a"(ret):"0"( rid +(( mid )<<16)) ,"b"(p1));
return ret;} 

static inline syscall2 (word rid,word mid ,dword p1, dword p2 ) { dword ret; 
     asm volatile("int $0x31":"=a"(ret):"0"( rid +(( mid )<<16)) ,"b"(p1),"c"(p2));
return ret;} 


static inline syscall3 (word rid,word mid ,dword p1, dword p2, dword p3 ) { dword ret; 
     asm volatile("int $0x31":"=a"(ret):"0"( rid +(( mid )<<16)) ,"b"(p1),"c"(p2),"d"(p3));
return ret;} 

static inline syscall4 (word rid,word mid ,dword p1, dword p2, dword p3, dword p4 ) { dword ret; 
     asm volatile("int $0x31":"=a"(ret):"0"( rid +(( mid )<<16)) ,"b"(p1),"c"(p2),"d"(p3),"S"(p4));
return ret;} 

static inline syscall5 (word rid,word mid ,dword p1, dword p2, dword p3, dword p4, dword p5 ) { dword ret; 
     asm volatile("int $0x31":"=a"(ret):"0"( rid +(( mid )<<16)) ,"b"(p1),"c"(p2),"d"(p3),"S"(p4), "D"(p5));
return ret;} 






# 22 "usertest.c" 2

# 1 "../../../head/api/process.h" 1
 










struct pidmsg {
  int pid;
  kProcess *proc;
};

extern struct kdsClient *pidClient;



enum process_pidtable_methods {
  PROC_PID_NEW=1,PROC_PID_STORE,PROC_PID_ENUM,PROC_PID_LOOKUP
};

static inline kProcess *pidLookup(int pid)
{
  struct pidmsg m={pid:pid};
  if (invoque__Q25ksyms3kds (pidClient,PROC_PID_LOOKUP,&m)==KDSE_OK)
    return m.proc;
  else return (void*)0L ;
}
  
static inline kStatus pidEnum(struct pidmsg *m)
{
  if (invoque__Q25ksyms3kds (pidClient,PROC_PID_ENUM,m)==KDSE_OK
      && m->pid!=-1) return 1 ;
  else return 0 ;
}

static inline void pidStore(int pid, kProcess *proc)
{ 
  struct pidmsg m={pid:pid,proc:proc};
  invoque__Q25ksyms3kds (pidClient,PROC_PID_STORE,&m);
}


static inline int pidNew()
{
  struct pidmsg m;
  if (invoque__Q25ksyms3kds (pidClient,PROC_PID_NEW,&m)==KDSE_OK)
    return m.pid;
  else return 0;
}











# 23 "usertest.c" 2

# 1 "../../../head/sys/display.h" 1



# 1 "../../../head/x86/console.h" 1







 


 


 








 
 
typedef enum kcolors{
  BLACK,BLUE,GREEN,CEYLAN,RED,MAGENTA,BROWN,LGREY,
  GREY,LBLUE,LGREEN,LCEYLAN,LRED,LMAGENTA,YELLOW,WHITE
} kcolors;








# 4 "../../../head/sys/display.h" 2


 
 

 
typedef struct console{
  char *base;
  char *limit;
  char *currpos;
  byte pitch;
  byte nbrows;
  byte color;
} console;


 
 
 































 

typedef enum dspAtom{
	DA_NONE=0,	 
	DA_ASCII,	 
	DA_BYTE,	 
	DA_WORD,	 
	DA_INT		 
} dspAtom;


typedef struct dspArea{
  void *data;   	 
  dspAtom basetype;	 
  byte x,y;		 
  byte color;		 
  char nbrows;		 
  char nbcols;		 
  char datasize;         
  char colpad;
} dspArea;

typedef struct dspBoxPattern {
  char upbar,dnbar,lfbar,rgbar;          
  char ulc,urc,dlc,drc;    
} dspBoxPattern;




void printbox(console *con,char x, char y, char w, char h, dspBoxPattern *ptrn);
void printarea(console *con,dspArea *a);
void printhline(console *con,char x,char y,char len,
		char stx,char etx,char txt);

void printvline(console *con,char x,char y,char len,
		char stx,char etx,char txt);

extern dspBoxPattern bigBox__Q212services$var7display ,smallBox__Q212services$var7display ;




void kprint__5ksyms (char *msg, ...);
void kprintc__5ksyms (console *con, char *msg,...);
extern console banners__Q212services$var7display [];



# 24 "usertest.c" 2

# 1 "../../../head/sys/resource.h" 1





 
typedef struct kresParams {
  dword params[7];
  word rid,mid;
} kresParams;

 






enum kresStatus {
  KRES_FREE=0,  
  KRES_USED=1,  
  KRES_NOKILL=0,  
  KRES_CALLKILL=2,  
};
struct kResource;
typedef int (kresMethod)(struct kResource*, kresParams*);

typedef struct kresClass {
  char *id;
  int nbMethods;
  void * (*new)(void *, kresParams*);
  kStatus (*kill)(void * desc);
  kresMethod *method[0];
} kresClass;

typedef struct kResource {
  kresClass *_class;
  void  *descr;
  dword extra;
  word owner;  
  word state; 
} kResource;

typedef struct kresSegment {
  int max;  
  int avl;  
  kMutex lock;
  kResource handle[0];  
} kresSegment;


# 25 "usertest.c" 2


# 1 "../../../head/slang.h" 1
 








# 36 "../../../head/slang.h"



























# 27 "usertest.c" 2


typedef enum syscodes{
  SC_PROC_EXIT,SC_PROC_OPEN,SC_PROC_CLOSE,SC_PROC_FORK,SC_PROC_THREAD,
  SC_PROC_EXEC,SC_PROC_GETPID
} syscodes;



extern char prog_end[];
extern char prog_data[];

int fakeFail()
{
   return -1;
}

 
int fakeRead(sfsFileImage *img, sfs_offset start, ulong size, void *to)
{
   enter__5ksyms (DBFILE,"fakeFile::read");
   sign__5ksyms ("read [%x .. %x[ from pseudo-file %x (size=%x)\n",
	start,start+size, img, img->filesize);
   if (start+size > img->filesize) return intleave__5ksyms (-1);
   sign__5ksyms ("memcpy ...");
   memcpy(to,img->buffer+start,size);
   sign__5ksyms ("copied: [%ac]\n",size,to);
   anykey__5ksyms ();

   sign__5ksyms ("done\n");
   return intleave__5ksyms (size);
}

sfsImageClass fakeFileClass={
   fakeRead,fakeFail,fakeFail
};

sfsFileImage fakeFile={
   _class:&fakeFileClass, buffer:prog_data
};


kdsClient*  programClient;
kdsClient*  spaceClient;

 





void st1init(struct kMsg *m)
{
  kProcess *newProc= (void*)0L ;
  kThread *t;
  enter__5ksyms (DBMISC,"newspace test init");
  log__5ksyms (KLOG_DEBUG,0,"new address space ready, descriptor=%x",pgCurrSpace());
  sign__5ksyms ("creating new process ...");
  anykey__5ksyms ();
  newProc=procCreate((void*)0L ,"userlevel demo",KPROC_USER);
  if (newProc) {
    getSysGlocals()->thread->pnfo=newProc;
    sign__5ksyms ("got pid=%i",newProc->pid);
    sign__5ksyms ("loading user program ...\n");
    anykey__5ksyms ();
     




  sign__5ksyms ("program local methods: %x, %x\n",programClient->methods[1],
       programClient->methods[2]);
  sign__5ksyms ("interface methods: %x, %x\n",programClient->imp->methods[1],
       programClient->imp->methods[2]);
  anykey__5ksyms ();
    
    invoque__Q25ksyms3kds (programClient,2,&fakeFile);
  } else {
    log__5ksyms (KLOG_LOG,0,"Failed to create new process :(");
  }

  leave__5ksyms ();
}
 






kresClass testResourceClass;

 
 

void * _concreate(kResource* res, kresParams *p)
{
   console *con= kalloc__5ksyms (KMEM_USER,sizeof(console));

   con->base= banners__Q212services$var7display [0].base + getSysGlocals()->thread->pnfo->pid*4;
   con->limit=con->base+4*(banners__Q212services$var7display [0].pitch);
   con->currpos=con->base;
   con->pitch= banners__Q212services$var7display [0].pitch;
   con->nbrows=4;
   con->color=LGREY;

   res->descr=con;
   res->state=KRES_USED;

   return con;
}

kStatus _conkill(void  *d)
{
  kfree__5ksyms (d);
  return 1 ;
}

 
int _getuptime(console *con, kresParams *p)
{
	log__5ksyms (KLOG_DEBUG,0,"get up time response is %i",uptime__6system );
  return uptime__6system ;
}


 




int _print(console *con, kresParams *p)
{
  log__5ksyms (KLOG_DEBUG,0,"print to console %x",con);
  kprint__5ksyms ("Hello World.\n");
  kprint__5ksyms ("This is user program PID %i\n", p ->params[4] );
  kprint__5ksyms ("The system is up since %i\n", p ->params[6] );
  return 0;
}

kresClass testResourceClass={
  "userlevel-test",3,_concreate,(void*)0L ,{
    (kresMethod*)_print,  
    (kresMethod*)_getuptime,  
  }
};
 







 
 








init()
{
  kStatus ok= 0 ;
  int f;
  struct pgSNMsg mm={PG_CLEANSPACE,st1init};


  enter__5ksyms (DBINIT,"userlevel::init");

  sign__5ksyms ("program local methods: %x, %x\n",programClient->methods[1],
       programClient->methods[2]);
  sign__5ksyms ("interface methods: %x, %x\n",programClient->imp->methods[1],
       programClient->imp->methods[2]);
  anykey__5ksyms ();

  if (!kresClassRegister("utst",&testResourceClass) &&
      ! lookup__Q25ksyms3kds ((void*)0L ,"system.resource-class.utst",(void*)0L ).ptr)
	return intleave__5ksyms (0 );

  fakeFile.filesize=prog_end - prog_data;
  ok= invoque__Q25ksyms3kds (spaceClient,1,&mm);

  return intleave__5ksyms (1 );

}




 
 
	 ;
 

