/******************************************************************************
 ** Test des threads.                                                        **
 **--------------------------------------------------------------------------**
 ** Construit 2 nouveaux threads qui vont afficher un indicateur d'activité  **
 ** sur la console principale.                                               **
 ** Pour faciliter le debug, on inclut aussi un handler supplémentaire pour  **
 ** PAGE FAULT qui affiche une trace des valeurs de %eip à partir de la      **
 ** suite de liens de %ebp et qui préserve le contenu du buffer d'affichage  **
 ** (pour le cas où on aurait des difficultés avec l'afficheur, justement;)  **
 **--------------------------------------------------------------------------**
 ** Remarque: on se sert directement de _pushBack pour activer les threads   **
 ** car il n'y a pas encore de scheduler disponible.                         **
 *****************************************************************************/

#define __INLINE_TESTS__

#include <sys/display.h>
#include <sys/thread.h>
#include <glocals.h>
#include <koLib/share.h>
#include <koLib/setavl.h>
#include <koLib/cursor.h>

extern dword last_eip;
extern int DbPid;

char activity[]="|/-\\|/-\\";
char activity2[]="]|[|";
extern int uptime;
extern console logCon;
kSemaphore *sem;
moClass *sstkclass;


void _dumpQueue(kDispatcher *d)
{
  kThread *t;
  sign("waitqueue for dispatcher %x(h=%x,t=%x)",
	d,d->queue,(d->queue)?d->queue->prev:NULL);
  for (t=d->queue;t;t=t->next)
	if (t->next) sign("[%4x](%x)->",t->TSS_ID,t);
	else sign("[%4x](%x)",t->TSS_ID,t);
  sign("done\n");
}

void _dumpTree(avlTree *tree, void (*show)(console *con,void* data))
{
  avlCursor *c;
  enter(DBSTORE|DBSUB,"dumpTree");

  sign("retreiving cursor...");
  if (c=avlMap(tree)) {
    void *p;
    sign("cursor = %x, class= %x, move=%x ",c,c->_class,c->_class->move);
    for(p=c->_class->move(c,SET_SEEKBOF);p;p=c->_class->move(c,SET_SEEKNEXT)) {
	sign("%x.",p);
	show(&logCon,p);
    }
    sign("done\n");
  }
  c->_class->dtor(c);
  leave();
}
#ifdef __INLINE_TESTS__
void test1() {
  int time;
  word gs,fs,es,ds;
  log(KLOG_LOG,0,"DispatchTest1> running task %x",kCurrentTask());
  log(KLOG_LOG,0,"DispatchTest1> task %x has display buffer %x",
	kCurrentTask(),getSysGlocals()->dsp_buffer);
  kprint("%C",CON_CLEAR);
  log(KLOG_LOG,0,"task %x has display buffer %x",
	kCurrentTask(),getSysGlocals()->dsp_buffer);

  asm ("mov $0x18,%%ax;movw %%ax,%%gs":::"eax");

  asm ("movw %%ds,%0":"=g"(ds));
  asm ("movw %%es,%0":"=g"(es));
  asm ("movw %%fs,%0":"=g"(fs));
  asm ("movw %%gs,%0":"=g"(gs));


  while(1) {
    time++;
    ksemWait(sem);
    kprint("%Ccurrent task is %x",CON_GOTO(1,1),kCurrentTask());
    kprint("%Cdisplay buffer %x, offset %x",CON_GOTO(1,3),
		getSysGlocals()->dsp_buffer,
		getSysGlocals()->dsp_ptr);
    ksemWait(sem);
    kprint("%C%c",CON_GOTO(10,10),activity[time%5]);
    kprint("%Cds=%4x es=%4x fs=%4x gs=%4x",CON_GOTO(2,12),ds,es,fs,gs);
    last_eip=0;
  }
}

void recursive() {
    int i,j;
start:
    kprint("%Ccurrent task is %x",CON_GOTO(1,1),kCurrentTask());
    kprint("%Cdisplay buffer %x, offset %x",CON_GOTO(1,3),
		getSysGlocals()->dsp_buffer,
		getSysGlocals()->dsp_ptr);
    ksemSignal(sem);
    last_eip=0;
    for (i=uptime;i==uptime;)
	kprint("%C%c",CON_GOTO(20,10),activity2[j%4]);
    j++;
    for (i=uptime;i==uptime;)
	kprint("%C%c",CON_GOTO(20,10),activity2[j%4]);
#ifdef __TEST_STACK_OVERFLOW__
    recursive();
#else
    goto start;
#endif
}

void test2() {
  int time;
  log(KLOG_LOG,0,"DispatchTest2> running task %x",kCurrentTask());
  log(KLOG_LOG,0,"DispatchTest2> task %x has display buffer %x (glocals@%x)",
	(dword)kCurrentTask(),getSysGlocals()->dsp_buffer,getSysGlocals());
  kprint("%C task %x: time @ %x",CON_GOTO(2,13),kCurrentTask(),&time);
  time=0x12345678;
  kprint("%C and time = %x",CON_GOTO(2,14),time);
  recursive();
}


#include <koLib/share.h>
#include <koLib/monitor.h>
struct rwStatus rw;

void test3() {
  int i;
  log(KLOG_LOG,0,"ReaderThread> running in TSS %4x",kCurrentTask());

  kprint("%C readers: .. writers: ..",CON_GOTO(2,18));
  kprint("%C w84read: .. w84wrt : ..",CON_GOTO(2,19));
  while (1) {
	threadShield();
	readProlog(&rw);
	kprint("%C%2i",CON_GOTO(12,18),rw.readers);
	kprint("%C%2i%C%2i",CON_GOTO(12,19),rw.okread.cnt,
			    CON_GOTO(24,19),rw.okwrite.cnt);
	for (i=0;i<0x1000;i++) kprint("%Creader %4x",
					CON_GOTO(40,18),kCurrentTask());
	readEpilog(&rw);
	threadUnshield();
	kprint("%C%2i",CON_GOTO(12,18),rw.readers);
	kprint("%C%2i%C%2i",CON_GOTO(12,19),rw.okread.cnt,
			    CON_GOTO(24,19),rw.okwrite.cnt);
	for (i=0;i<0x1000;i++) kprint("%Creader %4x",
					CON_GOTO(40,18),kCurrentTask());
  }
}


void test4() {
  int i;
  log(KLOG_LOG,0,"WriterThread> running in TSS %4x",kCurrentTask());
  kprint("%C readers: .. writers: ..",CON_GOTO(2,18));
  while (1) {
	threadShield();
	writeProlog(&rw);
	kprint("%C%2i",CON_GOTO(24,18),rw.writing);
	kprint("%C%2i%C%2i",CON_GOTO(12,19),rw.okread.cnt,
			    CON_GOTO(24,19),rw.okwrite.cnt);
	for (i=0;i<0x1000;i++) kprint("%Cwriter %4x",
					CON_GOTO(40,19),kCurrentTask());
	writeEpilog(&rw);
	threadUnshield();
	kprint("%C%2i",CON_GOTO(24,18),rw.writing);
	kprint("%C%2i%C%2i",CON_GOTO(12,19),rw.okread.cnt,
			    CON_GOTO(24,19),rw.okwrite.cnt);
	for (i=0;i<0x1000;i++) kprint("%Cwriter %4x",
					CON_GOTO(40,19),kCurrentTask());

  }
}

void showmo(console *con, void *d)
{
  register moObject *data=(moObject*)d;
  if (data) {
    sign("(right=%x, up=%x - ",data->ptrs.son[1],data->ptrs.up);
    sign("sel=%x, base= %x, size=%x",
	data->alist->selector,data->base,data->size);
  }
}

kThread *threads[20];

void killer() {
  int i,j,time,x;

  DbPid=kCurrentTask();

  enter(DBINIT,"killer thread");
  log(KLOG_LOG,0,"Killer thread running in TSS %4x",kCurrentTask());
  kprint("%C[ ]................",CON_GOTO(2,22));
  anykey();
  _dumpTree(&(sstkclass->objects),showmo);

  x=5;
  for (i=0;i<20;i++) {
	for(j=0;j<20;j++)
		for (time=uptime;time==uptime;)
		    kprint("%C%c",CON_GOTO(3,22),activity[time%4]);

	if (threads[i]) {
	sign("killing thread %4x",i);
	anykey();
	_dumpQueue(&sysDispatcher);
	threadKill(threads[i]->id);
	_dumpTree(&(sstkclass->objects),showmo);
	anykey();

	kprint("%C#",CON_GOTO(x,22));
	}
	x++;
  }
  kprint("%Call done",CON_GOTO(x,22));
  sign("killing self");
  threadKill(0);
}

kThread *t1,*t2;

irqHandler dispatchDebug_handler;
extern console logCon;
extern char dsp_buffer[];

//! Handler pour la commutation preemtpive.
kStatus dispatchDebugHandler(int no,void* d)
{
  int i;
  excCpuState *stat=(excCpuState*)no;
  kDispatcher *disp=(kDispatcher*) d;
  dword *ebp;

  char *oldbuffer=getSysGlocals()->dsp_buffer;

  getSysGlocals()->dsp_buffer=dsp_buffer;
  getSysGlocals()->dsp_ptr=0;

#ifdef __DISPLAY_MULTITASK_BUGGED__
  log(KLOG_LOG,0,"buffer=[");
  for (i=0;i<256;i++)
  if (oldbuffer[i]>31)
    kprintc(&logCon,"'%c'",oldbuffer[i]);
  else kprintc(&logCon,"%2x ",oldbuffer[i]);
  kprintc(&logCon,"]");
#endif
  logBackTrace((dword*)stat->ebp);
  kprintc(&logCon,"last interrupted eip:%x\n",last_eip);
  return FAIL;
}

extern int DbMsk,DbPid,skiplevel;

/**** modinit_h ****/
kStatus dispatchTest()
{
  int i;
  t1=threadCreate(&sysProcess,test1,KT_MAKECPUSTATE,NULL);
  t2=threadCreate(&sysProcess,test2,KT_MAKECPUSTATE,NULL);

  enter(DBINIT,"dispatcher::test");
  sstkclass=moFindClass(((kid32){name:"SSTK"}).id);

  sign("got threads %x and %x",t1->TSS_ID,t2->TSS_ID);
  irqSetHandler(exc(0x0e),&dispatchDebug_handler,
		dispatchDebugHandler,&sysDispatcher,
		IRQ_ACTIVE|IRQ_EXCEPTION,6);
  sign("allocating a new semaphore...");
  sem=ksemNew(1000);
  sign("got %x\n",sem);

  sign("initialising sharer...");
  rwsInit(&rw);
  sign("done\n");
  sign("-------------------  MULTITASKING ------------------\n");
  skiplevel=-1;
  anykey();
  sign("are you SURE ?\n");
  anykey();
  sign("are you REALLY sure ?\n");
  anykey();
  sign("are you SURE you are really sure ?\n");
  anykey();
  sign("okay then ...\n");
  if (t1) _defaultPushBack(t1);
  if (t2) _defaultPushBack(t2);

  sign("building readers...\n");
  for (i=0;i<15;i++) {
	threads[i]=threadCreate(NULL,test3,KT_MAKECPUSTATE,NULL);
	anykey();
  }
  sign("building writers...\n");
  for (i=15;i<20;i++) {
	threads[i]=threadCreate(NULL,test4,KT_MAKECPUSTATE,NULL);
	anykey();
  }

  sign("activating everyone.\n");
  anykey();
  for (i=0;i<20;i++) {
    sign("(%x)",threads[i]);
    anykey();
    threadActivate(threads[i]);
  }
  sign("done\n");

  {
    kThread* klr=threadCreate(NULL,killer,KT_MAKECPUSTATE,NULL);
    sign("activating killer thread\n");
    anykey();
    threadActivate(klr);
    DbPid=klr->TSS_ID;
  }
  log(KLOG_LOG,0,"Killer Thread Started");
  leave();
}
#endif
