/* -- slang -- */
/************************************************************
 ** Support code for the resource & errors tracking system **
 **--------------------------------------------------------**
 ** This component allows to keep track of what's being done*
 ** in a long action and what will have to be undone if the**
 ** action is cancelled.                                   **
 **--------------------------------------------------------**
 ** Initial release: pype@25.04.08                         **
 ************************************************************/


#include <sys/global.h>

#include <sys/tracking.h>
#include <slang.h>


symbols
group("ksyms.kAction")
     export("discard")

#undef KOLIST_ITEM_TYPE  //#
#define KOLIST_ITEM_TYPE koList*  //#!list
void kDiscardAction(void)
{
  kAction *current=kDropAction();
  koList *list=current->undo;

  while(list) {
    koList *cell=lCar(list);
    koList *next=lCdr(list);

    cmFree(kolistCellProvider,cell);
    cmFree(kolistCellProvider,list);
    list=next;
  }
}
//#!!
#undef KOLIST_ITEM_TYPE  //#


#undef KOLIST_ITEM_TYPE  //#
#define KOLIST_ITEM_TYPE kOperation*  //#!list
export("discard")
void kCancelAction(void)
{
  kAction *current=kGetAction();
  koList *list=current->undo;
  
  log(KLOG_ERROR,0,"%s cancelled on %x:%x (%i)",current->pname, errno); 

  while(list) {
    kOperation *op=lCar(list);
    koList *next=lCdr(list);
    
    if (op->d.fct>PG_SIZE) op->d.fct(op->d.item);
    else {
      log(KLOG_ERROR,(int)op->d.fct,"err %i: %s",op->d.item);
    }
    cmFree(kolistCellProvider,op);
    cmFree(kolistCellProvider,list);
    list=next;
  }

}
//#!!
#undef KOLIST_ITEM_TYPE  //#
end
end
