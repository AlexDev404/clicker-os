/*********************************************************************
 ** Primitives for semaphores access                                **
 **-----------------------------------------------------------------**
 ** only the ke_mutex is supported, busy waiting until a process    **
 ** scheduler appears in the system ;)                              **
 ** see info/parallel.nfo for more infos.                           **
 **-----------------------------------------------------------------**
 ** initial release: PYPE -- 12/9/00 - IA32 support                 **
 ** last debug:                                                     **
 ** last changes:                                                   **
 *********************************************************************/
//#define __NO_DEBUG__
#include <sys/global.h>
#include <sys/mutex.h>
#include <koLib/share.h>
#include <sys/thread.h>

//#define __MONITOR__
#define __TRUE_READWRITER__

void klockA(ke_mutex *m)
{
  if (m->task!=kCurrentTask()){
    while(kTestAndSet(&(m->mutex)));
  }
  m->level++;
}

void kLock(ke_mutex *m)
{
  if(m->task!=kCurrentTask()) {
    while (kTestAndSet(&(m->mutex)));
    /* level is now 0 */
    m->task=kCurrentTask();
  }
  m->level++;
}
    
void kUnlock(ke_mutex *m)
{
  m->level--;
  if (m->level==0) {
    m->task=0;
    m->mutex=0;
  }
}


/***********************************************************************
** Readers/Writers                                                    **
************************************************************************/

#ifdef __MONITOR__
int readers;
int writers;
int sharers;
#define count_reader readers++
#define count_writer writers++
#define count_sharer sharers++
#else
#define count_reader
#define count_writer
#define count_sharer
#endif

#ifndef __TRUE_READWRITER__
void kAccessRead(kRWshare *sharer)
{
  sign("getting read access for %x\n",sharer);
  if (sharer) {
    while (kTestAndSet(&(sharer->lock)));
    if (sharer->writing) {
      log(KLOG_SEVERE,KERR_LOCK,"write-locked sharer %x!",sharer);
      error("access conflict!");
    }
    sharer->readers++;
    count_reader;
    sharer->lock=0;
  }
}
void kAccessWrite(kRWshare *sharer)
{
  sign("getting write access for %x\n",sharer);
  if (sharer) {
    while (kTestAndSet(&(sharer->lock)));
    if (sharer->writing) {
      log(KLOG_SEVERE,KERR_LOCK,"double write sharer %x!",sharer);
      error("access conflict!");
    }
    if (sharer->readers) {
      log(KLOG_SEVERE,KERR_LOCK,"read-locked sharer %x!",sharer);
      error("access conflict!");
    }
    sharer->writing++;
    count_writer;
    sharer->lock=0;
  }
}
void kReleaseRead(kRWshare *sharer)
{
  sign("releasing read access for %x\n",sharer);
  if (sharer) {
    while (kTestAndSet(&(sharer->lock)));
    sharer->readers--;
    sharer->lock=0;
  }
}
void kReleaseWrite(kRWshare *sharer)
{
  sign("releasing write access for %x\n",sharer);
  if (sharer) {
    while (kTestAndSet(&(sharer->lock)));
    sharer->writing--;
    sharer->lock=0;
  }
}
void krwInit(kRWshare *sharer)
{
  *sharer=(kRWshare){lock:0,readers:0,writing:0};
  sign("sharer %x initialized\n",sharer);
  count_sharer;
}
#endif


/**** modinit_h ****/
kStatus sharersMonitor()
{
#ifdef __MONITOR__
  log(KLOG_LOG,0,"%i sharers, %i readers, %i writers",
	sharers,readers,writers);
#endif
}

/**** modinit ****
 {"sharers Monitor",INIT_STAGE4|INIT_MISC,sharersMonitor},
*****************/
