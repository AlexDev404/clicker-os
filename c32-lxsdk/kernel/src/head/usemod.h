#ifndef __USEMOD_H
#define __USEMOD_H

/*
#ifndef __MODULE__
#define __MODULE__
#endif
*/
#include <sys/svcstruc.h>
#include <sys/error.h>

#ifndef __MODULE_HELPER__
#ifdef __DEBUG__
extern void (*enter)(int mask, char *name);
extern void (*leave)();
extern void (*sign)(char *s,...);
extern void (*anykey)(void);
extern int  (*intleave)(int r);
#endif
extern void (*fatal)(char *cause);
extern void (*error)(char *cause);

#endif

#ifndef __DON_T_USE_KDS__
#include <sys/kds.h>


typedef int (*fctptr)(void *,...);

extern fctptr *kds_all_functions;
extern void *code32a;

enum kds_all_ordering {
  K_SEND,K_ADDCLIENT,K_UNREGISTERCLIENT,K_INVOQUE,K_LOCK,K_UNLOCK,
  K_REGISTER,K_UNREGISTER,K_LOOKUP,K_RLOOKUP,K_UPDATE,K_FINDPATH,
  K_INTERN,K_VALIDATE,K_DISCARD
};


static __inline__
kdsNamer* kdsFindPath(kdsNamer *from, char *path, char **terminal, int user)
{  return (kdsNamer*) kds_all_functions[K_FINDPATH](from,path,terminal,user);
}

static __inline__
kStatus kdsRegister(kdsNamer *n, char *path, kdsBindingFlag f, kdsValue val)
{  return (kStatus) kds_all_functions[K_REGISTER](n,path,f,val);
}

typedef kdsValue (_lookup_fct)(kdsNamer*, char*,byte*);

static __inline__
kdsValue kdsLookup(kdsNamer *n, char *path, byte *type)
{
	return ((_lookup_fct*)(kds_all_functions[K_LOOKUP]))(n,path,type);
}


static __inline__
char *kdsRLookup(kdsNamer *n, char *path,int uid)
{  return (char*)kds_all_functions[K_RLOOKUP](n,path,uid);
}

static __inline__
kStatus kdsUpdate(kdsNamer *n, char *path, kdsValue val)
{  return (kStatus)kds_all_functions[K_UPDATE](n,path,val);
}


static __inline__
kStatus kdsUnregister(kdsNamer *n, char *path)
{  return (kStatus)kds_all_functions[K_UNREGISTER](n,path);
}

static __inline__
char *kdsIntern(char *ext)
{ return (char *) kds_all_functions[K_INTERN](ext);
}

static __inline__
char* kdsValidate(char *i)
{ return (char *) kds_all_functions[K_VALIDATE](i);
}

static __inline__
void kdsDiscard(char*i)
{ kds_all_functions[K_DISCARD](i);
}

static __inline__
void kdsLock(kdsClient *me)
{ kds_all_functions[K_LOCK](me);
}

static __inline__
void kdsUnlock(kdsClient *me)
{  kds_all_functions[K_UNLOCK](me);
}

static __inline__
kdsError kdsSend(kdsService *svc, char *code, void *msg)
{ return (kdsError) kds_all_functions[K_SEND](svc,code,msg);
}

static __inline__
kdsClient *kdsAddClient(kdsService *svc,char *interface,char **names,kdsProcPtr **tbl)
{ return (kdsClient*) kds_all_functions[K_ADDCLIENT](svc,interface,names,tbl);
}

static __inline__
void kdsUnregisterClient(kdsClient *me)
{ kds_all_functions[K_UNREGISTERCLIENT](me);
}

static __inline__
kdsError kdsInvoque(kdsClient *me, int no, void *m)
{ return (kdsError) kds_all_functions[K_INVOQUE](me,no,m);
}

static void *kdsDoCheck(char *path)
{
  void *p=kdsLookup(NULL,path,NULL).ptr;
  if (!p) log(KLOG_SEVERE,KDSE_NOENT,"KDS auto-retrieve failed:\"%s\"",path);
  return p;
}

#endif

#ifndef __MODULE_HELPER__
extern void (*kprint)(char *msg, ...);
extern void (*kprintc)(console *con, char *msg,...);

extern void* (*kalloc)(kmemProp p,int size);
extern void* (*kealloc)(kmemProp p,int size,int extra);
extern kStatus (*kfree)(void *ptr);
extern kStatus (*kmRegister)(char *name,kmemProp p, void* base, dword size,
		void* manager, kmem_allocFct *alloc, kmem_freeFct *free);
#endif


#ifdef __DISPLAY_H
#ifdef __DSP_ENHANCED__
extern kdsClient *boxClient;
enum box_methods {BOX_PRINT=1,BOX_BOX,BOX_AREA,BOX_HLINE,BOX_VLINE};

extern dspBoxPattern *pSmallBox;
extern dspBoxPattern *pBigBox;

static __inline__ printbox(console *con,char x,char y,char w,char h,
			   dspBoxPattern pattern)
{ dspPrintBoxMsg m={con,x,y,w,h,pattern};
  kdsInvoque(boxClient,BOX_BOX,&m);
}
static __inline__ printarea(console *con,dspArea area)
{ dspAreaMsg m={con,area};
  kdsInvoque(boxClient,BOX_AREA,&m);
}

static __inline__ printhline(console *con, char x,char y,char len,char stx,
			     char etx,char txt) 
{ dspHlineMsg m={con,x,y,len,stx,etx,txt};
  kdsInvoque(boxClient,BOX_HLINE,&m);
}

static __inline__ printvline(console *con, char x,char y,char len,char stx,
			     char etx,char txt) 
{ dspHlineMsg m={con,x,y,len,stx,etx,txt};
  kdsInvoque(boxClient,BOX_VLINE,&m);
}
#endif
#endif

#ifdef __SHOWINFO_H
extern kdsClient *nfoClient;
enum nfo_methods {NFO_REGISTER=1,NFO_ACTION,NFO_UNREGISTER,NFO_TEST};

static __inline__ kStatus nfoRegister(char *name, void(*print)(console*))
{ 
  nfoRegisterMsg m={name,print};
  kdsInvoque(nfoClient,NFO_REGISTER,&m);
  return m.nb;
}

static __inline__ void nfoSetAction(char k, void(*action)(console *con,char k))
{
  nfoActionMsg m={k,action};
  kdsInvoque(nfoClient,NFO_ACTION,&m);
}

static __inline__ void nfoUnregister(char *name, int no)
{ 
  nfoRegisterMsg m={name,NULL,no};
  kdsInvoque(nfoClient,NFO_UNREGISTER,&m);
}

static __inline__ kStatus nfoTest(int no)
{ 
  nfoRegisterMsg m={nb:no};
  kdsInvoque(nfoClient,NFO_TEST,&m);
  return m.nb;
}

#endif

#ifdef __MOD_USE_SEGMENTS__
extern int (*segGetType)(word sel);
extern void *(*segGetBase)(word sel);
extern int (*segGetSize)(word sel);
extern word (*segSelect)(word ldt);
extern kStatus (*segFree)(word ldt, word idx);
extern kStatus (*segLock)(word ldt, word sel);
extern kStatus (*segUnlock)(word ldt, word sel);
extern kStatus (*segSet)(word ldt, word sel, int type,...);
extern void (*segTblInit)(void *tbl,int nbentries);
#define __SEGMENTS_AVAILABLE__
#else
#ifdef __X86_DESCRTBL_H
extern int (*segGetType)(word sel);
extern void *(*segGetBase)(word sel);
extern int (*segGetSize)(word sel);
extern word (*segSelect)(word ldt);
extern kStatus (*segFree)(word ldt, word idx);
extern kStatus (*segLock)(word ldt, word sel);
extern kStatus (*segUnlock)(word ldt, word sel);
extern kStatus (*segSet)(word ldt, word sel, int type,...);
extern void (*segTblInit)(void *tbl,int nbentries);
#endif
#endif

#ifdef __PAGING_H
// see <api/paging.h>

#endif


#ifndef __MODULE_HELPER__
#ifdef __KOLIB_SHARE_H
void (*ksemWait)(kSemaphore *s);
kStatus (*ksemTry)(kSemaphore *s);
void (*ksemSignal)(kSemaphore *s);
kSemaphore* (*ksemNew)(int count);
void (*ksemKill)(kSemaphore *me);

extern struct rwshare_class *rwclass;
#define readProlog(s) rwclass->readProlog(s)
#define readEpilog(s) rwclass->readEpilog(s)
#define writeProlog(s) rwclass->writeProlog(s)
#define writeEpilog(s) rwclass->writeEpilog(s)
#define rwsInit(s) rwclass->init(s)

#endif
#ifdef __MSGQ_H
kQueue* (*kmsgNew)(int places, void* xbase, int xsize);
void (*kmsgKill)(kQueue *q);
void (*kmsgGet)(kQueue *q,struct kMsg *target, void* xitem);
void (*kmsgPut)(kQueue *q,struct kMsg *message, void* xitem);
#endif
#ifdef __THREAD_H
void (*threadShield)();
void (*threadUnshield)();
kStatus (*threadKill)(word tss);
kThread *(*threadCreate)(kProcess *pnfo,void *entry,
		      ktFlags present, ktInit *params);
#endif

#ifdef __INTERRPT_H

void (*irqSetHandler)(int intno, irqHandler *toset,
		      int(*code)(int,void*), void *data,
		      irqFlags flags, int priority);

/*! remove a handler from a list */
void (*irqRemoveHandler)(int intno, irqHandler *toset);
/*! attach a task to an interrupt handler */
void (*irqInstallTask)(int no, word tss);
void (*irqInstallHandler)(int no, void (*hndlr)(),int dpl);
#endif
#endif
#endif
