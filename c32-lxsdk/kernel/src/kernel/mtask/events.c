/*! \file events.c ********************************************
 ** \brief Events handling and management                    **
 **                                                          **
 ** The events subsystem is planned to dispatch events through*
 ** the different threads that are running on the system.    **
 *//*--------------------------------------------------------**
 ** Initial release : pype - 28.04.01                        **
 ** This code is not yet used in the system                  **
 *************************************************************/

#include <sys/global.h>
#include <sys/kalloc.h>
#include <sys/thread.h>
#include <sys/events.h>

//! this is a trick to ensure they won't display ;)
#define DBEVENT 65535


#define newPending() (ePending*)kalloc(KMEM_USER,sizeof(ePending))
#define freePending(x) kfree(x)
#define newRequest() (eRequest*)kalloc(KMEM_KERNEL,sizeof(eRequest))
#define freeRequest(x) kfree(x)


/*********************************************************************
 ** Add code for events management:
 ** - eSetup(handler, eid_range, requested priority, kernel/user mode.
 ** - eCancel(eid) : removes the handler for the given id.

 ** xxx there should be possible to restore the old handler (kernel)
 *********************************************************************/








#ifdef __OLDIES__
//--------------------------------------------------------------------
//! Positionne une définition d'évènement dans la liste "pending"
/*! La liste des évènements en attente est ordonnée en fonction de la 
 *  classe indiquée dans le descripteur de l'évènement.
 *///-----------------------------------------------------------------
void _event_append(eDefinition *def, kThread *th)
{
  ePending *n, *p, *t;
  enter(DBPROC|DBSUB|DBEVENT,"event::append");
  
  n=newPending();
  n->class=def->class;
  n->def=def;
  sign("sweeping...");
  for (p=NULL,t=th->e_pending;t;p=t,t=t->next)
    if (t->class < n->class) break;
  if (p) {
    sign("inserting event %x after %x",def->id,p->def->id);
    n->next=p->next;
    p->next=n;
  } else {
    sign("first pending event %x",def->id);
    n->next=th->e_pending;
    th->e_pending=n;
  }

  leave();
}


//-------------------------------------------------------------------------
//! Dispatch an event.
/*! We have basically 2 types of events : kernel-type (the event handler is
 * called directly at microkernel level) and user-level events.         
 * user-level events are processed as soon as the kernels returns to user
 * mode. If a user-level event is found, the function returns with 'FAIL' (?)
 *///----------------------------------------------------------------------
kStatus eProcess(kThread *th, ePending *event)
{
  if (event->def->flags & EF_KERNEL) {
    eFunction* fct=(eFunction*)event->def->handler.off;
    int id=event->def->id;

    enter(DBPROC|DBEVENT,"event::process(K)");
    th->stat=(th->stat&~KT_EVENTMASK)|KT_PROCESSINGEVENT;
    th->e_pending=event->next;
    freePending(event);
    sign("calling back %x for event %x", fct, id);
    fct(id);

    return intleave(SUCCESS);
  } else {
    enter(DBPROC|DBEVENT,"event::process(U)");
    
    return intleave(FAIL);
  }
}

//----------------------------------------------------------------------
//! Décodage des demandes d'évènements
/*! Pour chaque identificateur d'évènement dans la liste "incoming", on 
 *  retrouve le descritpeur d'évènement et on classe l'évènement dans 
 *  la liste "pending".
 *///-------------------------------------------------------------------
void ePreprocess() 
{
  struct avl_object *registered;
  eRequest *req,*req_next;
  eDefinition *def;
  kThread *th=getSysGlocals()->thread;
  
  enter(DBPROC|DBEVENT,"events::preprocess");
  registered=th->pnfo->events;
  sign("decoding events with %x",registered);
  kSysLock(&(th->e_lock));
  for (req=th->e_incoming;req;req=req_next) {
    sign("(0x%x)",req->id);
    def=(eDefinition*)avlFind(registered,&(req->id));
    if (def) {
      sign(":%x ",def);
      _event_append(def,th);
    }
    req_next=req->next;
    freeRequest(req);
  }

  th->stat=(th->stat&~KT_EVENTMASK)|KT_PENDINGEVENT;
  kSysUnlock(&(th->e_lock));
  sign("done\n");
  sign("now processing event %x",th->e_pending);
  while (th->e_pending && 
	 th->e_pending->class>th->e_level &&
	 eProcess(th,th->e_pending))
    sign("now processing event %x",th->e_pending);
  leave();
}

#endif

//! supprime tout évènement en attente
/*! aussi bien les "incoming events" que les "pending events" seront détruits
 */
void eDiscardAll(kThread *t)
{
}

