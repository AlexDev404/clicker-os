/************************************************************
 ** Support code for the resource & errors tracking system **
 **--------------------------------------------------------**
 ** This component allows to keep track of what's being done*
 ** in a long action and what will have to be undone if the**
 ** action is cancelled.                                   **
 **                                                        **
 ** kActions framework also allows the LOG to be more effi-**
 ** -cient, keeping track of things that happen during a   **
 ** given action in an action-dedicated buffer that can be **
 ** simply dismissed if the action succesfully completes.  **
 **--------------------------------------------------------**
 ** Initial release: pype@25.04.08                         **
 ************************************************************/
@plugin "symbols.pl","client.pl","list.pl"

#include <sys/global.h>

client "sys.error":log as log;

#include <sys/tracking.h>




group "ksyms.kAction" {
     

void export("discard") kDiscardAction(void)
{
  kAction *current=kDropAction();
  @list(kOperation*) list=current->undo;

  while(list) {
    kOperation *cell=car list;
    koList *next=cdr list;

    cmFree(kolistCellProvider,cell);
    cmFree(kolistCellProvider,list);
    list=next;
  }

  if (current->log[0] || current->log[1]) 
    logActionDiscarded(current);
}


void export("cancel") kCancelAction(void)
{
  kAction *current=kGetAction();
  @list(kOperation*) list=current->undo;

  if (current->log[0] || current->log[1]) 
    logActionCancelled(current);
  else  
    log(KLOG_ERROR,0,"%s %s cancelled on %x (%i)",
	current->_class?current->_class:"<init>", current->pname, 
	current->object, errno); 

  while(list) {
    kOperation *op=car list;
    koList *next=cdr list;
    
    if ((void*)op->d.fct>(void*)PG_SIZE) op->d.fct(op->d.item);
    else {
      log(KLOG_ERROR,(int)op->d.fct,"err %i: %s",op->d.item);
    }
    cmFree(kolistCellProvider,op);
    cmFree(kolistCellProvider,list);
    list=next;
  }

  getSysGlocals()->action=current->prev;
}
}
