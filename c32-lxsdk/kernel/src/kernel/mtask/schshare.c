/*****************************************************************
 ** Sharing policy for the scheduler interface. According to    **
 ** the specific behaviour of this interface, we don't use the  **
 ** usual reader/writer share policy                            **
 **-------------------------------------------------------------**
 ** Initial release : pype @ long time ago
 ** Last debug : pype @ 1.7.3 : misinitialized :-/              **
 *****************************************************************/

#include <sys/global.h>
#include <sys/thread.h>
#include <sys/kds.h>
#include <koLib/share.h>
#include "noexport.h"

struct rwshare_class schedShareClass;


void schedRelease(struct rwStatus *rws)
{
#ifndef __MULTIPROCESSORS_SUPPORT__
   { dword __flags=getSysGlocals()->thread->sched_stat_save;
#endif
   kSysUnlock(&(rws->mon->lock));
}

void schedAccess(struct rwStatus *rws)
{
   kSysLock(&(rws->mon->lock));
#ifndef __MULTIPROCESSORS_SUPPORT__
   getSysGlocals()->thread->sched_stat_save=__flags;
   }
#endif
   sign("getting access for scheduler\n");
}

void schedInit(struct rwStatus *rws)
{
   rws->_class=&schedShareClass;
   rws->mon=ksemNew(0);
}


struct rwshare_class schedShareClass={
   schedAccess,schedRelease,schedAccess,schedRelease,schedInit
};



/**** modinit_h ****/
kStatus installSchedShare()
{
  kdsService *svc;
  kdsInterface *itf;

  enter(DBINIT,"install Scheduler Sharing");
  sign("retrieving service...");
  svc=(kdsService*)_kds("services.sys.scheduler").ptr;

  if (svc) {
    sign("%x\nlooking for default interface...",svc);
    if(( itf=kdsGetInterface(svc,"default",KDSS_NONE) )) {
      sign("%x\n",itf);
      itf->sharer._class=&schedShareClass;
      sign("share policy modified\n");
      return intleave(SUCCESS);
    }
  }
  return intleave(FAIL);

}


/**** modinit ****
	{"scheduler sharer",INIT_STAGE3|INIT_USES+1,installSchedShare},
******************/

