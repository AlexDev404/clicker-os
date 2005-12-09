/******************************************************************
 ** Array definition of the sets.                                **
 **--------------------------------------------------------------**
 ** The datas are stored in an array of items.                   **
 ** The maximal amount of items is fixed at the array creation.  **
 ** The datas are not necessarly sorted                          **
 ** 
 ** NEVER USED YET.
 **--------------------------------------------------------------**
 ** Initial Release 25/8/00 (Pype)                               **
 ** Last Debug      -nope-                                       **
 ** Last Change     -nope-                                       **
 ******************************************************************/

#include <sys/global.h>
#include <koLib/setArray.h>


static kStatus add(struct setObject *me,void *item,void *key)
{
  register setArray *this=(setArray *me);
  dword *present=this->extra;
  int i,pos=0;
  
  for (i=0;i<(this->nbitems/dword_width);i++){
    if (present[i]!=SET_FULL) {
      for(pos=i*dword_width;setGetBits(present,pos,1);pos++);
      setSetBits(present,pos,1,SET_BUSY);
      (this->datas+pos)->item=item;
      (this->datas+pos)->key=key;
      return SUCCESS;
    }
  }
  return FAIL;
}

static kStatus del(struct setObject *me,void *key)
{
  int i;
  register setArray *this=(setArray *me);
  for(i=0;i<nbitems;i++)
    if(!compare((this->datas+pos)->key,key)) {
      setSetBits(this->extra,pos,1,SET_FREE);
      return SUCCESS;
    }
  return FAIL;
}

static kStatus find(struct setObject *me,void *key)
{
   register setArray *this=(setArray *me);
   int i;

static setClass _class={
  initSetClassCopy(kNOID,SET_NOALLOC|SET_NOTSORTED,add,del,find,map,NULL)
};






    
    
