/************************************************************
 ** Monitors support packages
 **----------------------------------------------------------
 ** Monitors are synchronizing abstraction usefull for reader
 ** and writers problem. In Clicker, they are implemented by
 ** semaphores.
 **----------------------------------------------------------
 ** Initial Release : Pype&Kris 1999 - Chiffres project
 ** Last Change : Pype - 02.05.01 - porting to Clicker.
 ************************************************************/


#ifndef __KOLIB_MONITOR_H
#define __KOLIB_MONITOR_H

#define monEnter(x) ksemWait(x)
#define monLeave(x) ksemSignal(x)

//! Wait for a condition to appear
static __inline__ void condWait(kMonitor *mon,kmonCondition *cond)
{
  cond->cnt++;
  ksemSignal(mon);
  ksemWait(cond->sem);
  cond->cnt--;
}

//! signals a condition has occured
/* This is a lightweigh version of monitors: a condition can occur only
 * when exiting the monitor
 */
static __inline__ void condSignalAndLeave(kMonitor *mon, kmonCondition *cond)
{
  if (cond->cnt) 
    ksemSignal(cond->sem);
  else ksemSignal(mon);
}

//! test if threads are waiting for the condition
static __inline__ condPending(kmonCondition *cond)
{
  return cond->cnt;
}

//! initialise a condition
static __inline__ condInit(kmonCondition *cond)
{
  cond->sem=ksemNew(0);
  cond->cnt=0;
}



#endif
