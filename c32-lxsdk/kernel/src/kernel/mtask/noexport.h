/****************************
 ** here comes the definition internal to the mtask (mozart) component
 ****************************/

#ifndef __MTASK_NOEXPORT
#define __MTASK_NOEXPORT

#define private

#ifdef __COMPONENT__
#define __COMPONENT__ MOZART
#error "__COMPONENT__ already defined"
#else
#define __COMPONENT__ MOZART
#endif

/**
 ** ASM function defined in core/control.asm
 ** watch out: new_esp0_var is a place to store the new ESP0 (computed
 ** by the asm function to save the system stack content)
 **/
void user_callback(dword* new_esp0_var, dword eip, dword cs, dword eflags,
		   dword esp, dword ss, dword ds);



// make sure the pid belongs to group.
kStatus procCheckGroup(kPid pid, kPid group) ;

void procNewThread(kProcess *proc,struct kThread *thread);
kStatus procRemoveThread(kProcess *proc, word tss, byte self, hydeContext *hc);
struct kThread *procFindThread(kProcess *proc, word tss);


// from control.asm
void processIrqEnd();

void resume_switch();
void stack_switch(void*, void*);
void task_switch(int, int, void*);
struct excCpuState;
void irqDumpState(struct excCpuState *st);

kStatus killThreadJob(struct kMsg *job);


// for dispatch.c
#define __NO_DEFER__
#define DBDISPATCH DBINT|DBPROC|DBSYNC
#define DBSCHED DBPROC|DBSYNC|DBEVENT

extern kProcess sysProcess;
extern struct kDispatchParams _defaultScheduler;
struct kDispatcher;
extern struct kDispatcher sysDispatcher;
void dispatchNext(struct kDispatcher *me, int backme);



// borrowed from mem/noexport ::)
union ia32_descriptor *_segGet(word sel, word ldt);
#ifdef __USING_EVENTS__
void eDiscardAll(kThread *t);
kStatus eDoEventsProcessing(kStatus preprocess);
#endif

struct glocalEvents;
void eKickBlocked(struct glocalEvents *events);


#define HYDE_MAXDYNJOBS 32
extern kQueue *mrHydeJobList;

#ifdef __USING_EVENTS__
/*!
 * \class eMsg
 * Events messages. This has code to generate and free message objects.
 * don't forget to call the _initMsgClass function before using _newMsg.
 */

#define EVT_MSG_BLOCKS 16 //still 64Kb of messages allowed :)
#define DBEALLOC DBEVENT|DBMEM
#define DBESTORE DBEVENT

#include <koLib/setavl.h>
#include <sys/eclass.h>
private eMsg* _newMsg(eId id, dword data1, dword data2);
private void _disposeMsg(eMsg *m);
private void eFlush(eQueue *q);
private eQueue* _newQueue(kThread *owner);
kStatus _checkEventGlocals(struct sysGlocals* sg);
private eStore* _newStore(struct kProcess *owner, char* pname, eId mask);
private kStatus _initEventClass();
eDefinition* _newDefinition(int from, int to);
kStatus _disposeDefinition(eDefinition *def);
#endif
#endif
