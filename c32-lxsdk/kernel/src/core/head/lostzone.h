/*************************************************************************
 ** Lost zone controler                                                 **
 **---------------------------------------------------------------------**
 ** C interface to the asm module lostz2.asm for low-level memory mgt.  **
 ** Despite nearly the whole system is now in C, i'll keep LOSTZONE in  **
 ** Assembler because its interface is defined through registers and it **
 ** might be tricky to change calls to LOSTZONE in the rest of ASM-part **
 **---------------------------------------------------------------------**
 ** Initial Release:	PYPE -- 12/09/00:	       			**
 ** Last Change: Pype -- 13.10.00 : MemMap SEEK mechanism.	        **
 ** Last Debug:  Pype -- 03.10.00 : MemMap is a mmObject, not a *mmObjet**
 ************************************************************************/
#include <sys/global.h>
#include <einstein.h>

#ifndef __LOSTZONE_H
#define __LOSTZONE_H

#error "OBSOLETED INTERFACE -- consider using mem/memmap.h or mem/lostzone.h instead"

#define __LOST_ASM__
#define ZONE_GRAN 16
#define BOX_SIZE 65536
//#define PAGE_GRAN 4096
//#define __PARANOIA__

/* <<lzZone>>: structure of a zone managed by *LOST*. magic value
   is normally set to 'LOST'. the cells are put in a doubble-linked
   list, starting with "first" field of #lzObject#.
*/
typedef struct lzZone{
  kid32 magic;
  int size;
  struct lzZone *next;
  struct lzZone *prev;
} lzZone;


/* <<lzObject>>:
   The lostZone controller. start with a #sysObject# header describing
   it's name (a kid32) and version. Note that virtual function should 
   *not* be called directly while it requieres some argument in registers.
*/

typedef struct lzObject{
  sysObject head;
  struct {
    kid32 magic;
    int size;
    lzZone *list;
    word selector;
    word nbBoxes;
  } first;
#ifdef __LOST_ASM__
  void (*add)();
  void (*get)();
  void (*refresh)();
  dword private[3];
#else
  lzAdd *add;
  lzGet *get;
  lzFresh *fresh;
  dword private[2];
  lzFuse *fuse;
  dword entries[0];
#endif

} lzObject;

typedef struct lzInitStruct {
  word segment;
  word nbBoxes;
  void *base;
  lzObject *to;
} lzInitStruct;

#ifdef __LOST_ASM__  
extern sysObjectClass lzClass asm("lzClass");
#else
extern sysObjectClass lzClass;
#endif
#ifndef __MODULE__
extern lzObject lzSystem /*asm("lostZn")*/;
#endif

/* lzAdd, lzRefresh and lzGet are inline-functions that will call
   the respective methods add(), get() and refresh() with correct
   arguments in registers.
   Check lostz2.asm for more informations.
*/
#ifdef __LOST_ASM__
#ifdef __IA32__
static
__inline__ lzZone* lzAdd(lzObject *me,void *pos,int size)
{
  lzZone *ret;
  asm volatile("call *%1":"=a" (ret):
	       "m" (me->add), "d" (me), "D" (pos), "c" (size));
  sign("new zone @%x",ret);
  return ret;
}

static
__inline__ void* lzGet(lzObject *me,int size)
{
  void *ret;
  asm volatile("call *%1":
	       "=a"(ret):
	       "m" (me->get), "d" (me), "c" (size):
	       "cc");
#ifdef __PARANOIA__
  lzCheck(me,size,ret);
#endif
  return ret;
}

static
__inline__ int lzRefresh(lzObject *me)
{
  int ret;
  asm volatile("call *%1":"=a" (ret):"m" (me->refresh), "d" (me));
  return ret;
}
#endif /* ia32 */
#endif /* lost.asm */
#endif /* lostzone.h */

#ifdef __OBSOLETE__

#ifndef __MEMMAP_H
#define __MEMMAP_H
  
typedef enum mmAttrib {
mmUSERUSED=0,mmUSERFREE,mmSYSUSED,mmSYSFREE
} mmAttrib;

typedef struct mmObject {
  sysObject head;
  
  void (*area)();  /* change the status of a whole area */
  void (*seek)();  /* seek a given page */
  void (*page)();  /* change the status of a single page */
  void (*fresh)(); /* freshen internals */

  void *base;
  int mapsize;
  void *oldpointer;
  int flags;

  int nbPages[4];
  int low[4];
  int high[4];
  int last[4];
} mmObject;


#ifndef __MODULE__  
extern void *mmPtr /*asm("mmPtr")*/;
extern mmObject MemMap/* asm("MemMap")*/;
#else 
extern void* mmPtr;
extern mmObject *_MemMap;
#define MemMap (*_MemMap)
#endif


#ifdef __IA32__
//------------------------------------------------------------
//! modifies a page's attributes
/*! \param pos : page number to be modified
 *  \param attr: one of possible page attributes
 *///---------------------------------------------------------
static __inline__
void mmPage(void *pos,mmAttrib attr)
{
#ifdef __PARANOIA__
  if (pos<l2a(0)) {
     sign("pos=%x, l2a(0)=%x",pos,l2a(0));
     fatal("attempt to change a SOS-class page!");
  }
#endif
  asm volatile("call *%0"::
	       "m" (MemMap.page), "D" (a2l(mmPtr)),
	       "a" (attr), "b" ((int)pos>>12));
}

//------------------------------------------------------------
//! change attribute for a range of pages
/*! \param pos : absolute (and aligned) address of the first page
 *  \param size: how much pages are to be modified
 *  \param attr: new attributes for the page
 *///---------------------------------------------------------
static __inline__
void mmArea(void *pos, int size, mmAttrib attr)
{
  asm volatile("call *%0"::
	       "m" (MemMap.area), "D" (a2l(mmPtr)),
	       "a" (attr), "b" ((int)pos), "c" (size));
}
#endif /* IA32 */

//! function type for seek callback
typedef int (mmFoundFct)(dword page,void *custom);

//! seek function - internal use - shouldn't be called as is
void mmSeekPage(int (*found)(),mmAttrib t) asm("mmSeekPage");

//! pointer to the external function to be called
extern mmFoundFct *mmCustomCode;
//! datas to be given to the function.
extern void* mmCustomData;

//! seek method
int mmDefltFound() asm("_mmDefltFound");
static __inline__
void mmSeek(mmFoundFct *f,void *d,mmAttrib t)
{
  mmCustomCode=f;
  mmCustomData=d;
  mmSeekPage(mmDefltFound,t);
}
#endif /* memmap.h */
#endif
