/*****************************
 ** Structure d'un scheduler
 **---------------------------
 **
 ******************************/

#ifndef __SCHED_H
#define __SCHED_H
#include <sys/thread.h>

typedef struct kDispatchParams {
  int urg_quantum; //!< the initial quantum for urgent threads
  int quantum; //!< the initial quantum for regular threads
  void (*pushBack)(kThread *t); //!< what to do with a done thread ?
} kDispatchParams;

typedef struct kDispatcher {
  int cpuId;        //!< identifies the CPU we're running on. 0=boot processor
  kThread *curr;    //!< the current running thread
  int quantum;      //!< the remaining time-quantum
  kThread *urg;     //!< the urgent-queue
  kThread *queue;   //!< the regular queue
  kDispatchParams *sched; //!< some dispatching parameters (from scheduler).
  kThread *old; //!< the last thread we executed.
  int loop; //!< used to count internal loops when some thread cannot resume.
} kDispatcher;

void procSwitch(kDispatcher *d);
void procSetParams(kDispatcher *d, kDispatchParams *p);
kDispatchParams *progGetParams(kDispatcher *d);

#endif
