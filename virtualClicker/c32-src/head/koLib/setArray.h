/******************************************************************
 ** Array definition of the sets.                                **
 **--------------------------------------------------------------**
 ** The datas are stored in an array of items. The maximal amount**
 ** of items is defined when the array is created.               **
 **--------------------------------------------------------------**
 ** Initial Release 25/8/00 (Pype)                               **
 ** Last Debug      -nope-                                       **
 ** Last Change     -nope-                                       **
 ******************************************************************/

#include <koLib/sets.h>
#include <koLib/bitfield.h>

typedef struct setArray{
  setObject super;
  int nbitems;       /* storage-size in items */
  dword *extra;      /* pointer to the "flags" part of setArrayDatas */
  setBinding *datas; /* pointer to the "datas" part of setArrayDatas */
} setArray;

/* a setArray stores 66-bits informations for each item, separated
   in 2 32-bits fields (key and dataptr) and 1 bitfields (present)
*/
#define setArrayDatas(__name,__nbitems) \
struct __name{ \
  dword flags[bitarray(__nbitems,1)]; \
  setBinding datas[__nbitems]; \
}

#define SET_FULL ~0L  
#define SET_BUSY 1
