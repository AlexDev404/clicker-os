#include <signal.h>
#include <stdio.h>
#include <stdarg.h>
#undef NULL
#include "clicker.h"
int kalloc_count;
int kalloc_mem;
int kfree_count;

void clickerExit() {
  fprintf(stderr,"Clicker Simulation status:\n");
  fprintf(stderr,"%i calls to kalloc, %x bytes requested\n",
	 kalloc_count,kalloc_mem);
  fprintf(stderr,"%i calls to free\n",kfree_count);
  _exit();
};

void clickerFatal() {
  fprintf(stderr,"Clicker Simulation aborted by SIGSEGV");
  fatal(NULL);
}

void clickerInit() {
  atexit(clickerExit);
  signal(SIGINT,clickerExit);
  signal(SIGSEGV,clickerFatal);
  koListInit();
  fprintf(stderr,"Clicker Simulator Ready\n");
}

void kprint(char *s,...)
{
  printf("kprint(\"%s\",...);",s);
}


void log(kErrlevel lvl, kError code,char *format,...)

{
  //  printf("LOG [%i]: %s\a\n",lvl,format);
  va_list args;
  va_start(args,format);
  //  kSysLock(&logLock);
  printf("LOG[%i]\a",lvl);
  vprintf(format,args);
  printf("\n");
  //  kdsInvoque(logClient,1,&m);
  //  kSysUnlock(&logLock);
}


void* kalloc(kmemProp f, int s)
{
  enter(DBMEM,"kalloc");
  kalloc_count++;
  kalloc_mem+=s;
  return xleave(void*,calloc(1,s));
}

kStatus kfree(void* s) {
  enter(DBMEM,"kfree");
  cfree(s);
  kfree_count++;
  leave();
  return SUCCESS;
}

void* kealloc(kmemProp p,int size,int aln)
{
  enter(DBMEM,"kealloc");
  kalloc_count++;
  kalloc_mem+=size;
  return xleave(void*,calloc(1,size));
}

void irqDumpState(void *st)
{
  dword cr0;
  sign("-----\n");
  sign("cpu state simulated!\n");
  sign("-----\n");
}

void enablePaging()
{
  fprintf(stderr,"WARNING: paging not supported by this simulator.\a\n");
}


kStatus kmRegister(char *name,kmemProp p, void* base, dword size, void* manager,
		   kmem_allocFct *alloc, kmem_freeFct *free) {
  error("kmRegister not simulated");
}

void kmSetFull(void *man,int full){
  error("kmSetFull not simulated");
}

void kAccessRead(kRWshare *s){ sign("getting read lock on %x",s);}
void kAccessWrite(kRWshare *s){ sign("getting write lock on %x",s);}
void kReleaseRead(kRWshare *s){ sign("removing read lock on %x",s);}
void kReleaseWrite(kRWshare *s){ sign("removing write lock on %x",s);}
void krwInit(kRWshare *s) { sign("initialiZing RW sharer %x",s);}

void fake_exit()
{
  printf("regular SOS_exit()\n");
  exit(0);
}

void fake_crash()
{
  printf("SOS_crash() exits\n");
  fatal("SOS_crash");
}

void fake_map() {
  char *name;
  void *target;
  FILE *f;
  int size;
  asm volatile("nop":"=d" (name));
  f=fopen(name,"r");
  fseek(f,0,SEEK_END);
  size=ftell(f);
  fseek(f,0,SEEK_SET);
  target=(void*)calloc(1,size);
  fread(target,1,size,f);
  fclose(f);
  asm volatile("nop"::"a" (target), "c" (size));
}

void fake_show() {}
void fake_print() {}
void fake_ver() {}

struct SOSapi {
  void (*exit)();
  void (*crash)();
  void (*ver)();
  struct kInitHeader *env;
  void (*map)();
  void (*show)();
  void (*print)();
  void *future;
}Sapi = {
  fake_exit,fake_crash,fake_ver,NULL,fake_map,fake_show,fake_print,NULL
};

#include <koLib/share.h>
void ksemWait(kSemaphore *s)
{
  if (s->count) s->count--;
  else fatal("wait on a zero semaphore in a single-threaded simulation.");
}
kStatus ksemTry(kSemaphore *s)
{
  if (s->count) s->count--;
  else return 0;
  return 1;
}
void ksemSignal(kSemaphore *s)
{
  s->count++;
}

kSemaphore* ksemNew(int count)
{
  return calloc(sizeof(kSemaphore),1);
};
void ksemKill(kSemaphore *me)
{
  if (me)
    cfree(me);
}

logBackTrace()
{
}


int skiplevel;
