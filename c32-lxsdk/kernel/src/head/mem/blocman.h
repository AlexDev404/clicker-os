/****************************************************************************/
/*! \file                                                                   **
 ** \brief	Bloc Manager              				    **
 ** Class:	Memory Object						    **
 ** User:	Anyone who needs it?					    **
 ** UserLevel:	Kernell? or system programs (DPL1)			    */
/**=========================================================================**
 ** Goal: 	A 'useless' memory allocator that support stupid functions  **
 ** 		like "malloc" and "free" for allocating system memory using **
 **		a Lost Zone and the pager. No expansion, no migration,      **
 **		no virtualization.                                          **
 **-------------------------------------------------------------------------**
 ** Dlod-var:	ZoneGran: granularity of a zone (from *LOST* controller)    **
 **		PageGran: page granularity (from processor)		    **
 **		&base	: reference to the base of segment (actually _code32**
 **-------------------------------------------------------------------------**
 ** Writer: 	Pype - 3/11/98						    **
 ** Last change:02/02/99: new conventionCall for Btree			    **
 **   pype - 19.03.02 - Adapted to C version of lostzone                    **
 ** Last debug: none							    **
 ****************************************************************************/
#ifndef __BLOCMAN_H
#define __BLOCMAN_H
#include <mem/lostzone.h>
#include <mem/memobj.h>
#include <sys/kalloc.h>

//! identifier strings
#ifdef __OBSOLETE__
#define BLOC_MAGIC id('B','L','O','C')
#define HOST_MAGIC id('H','O','S','T')
#else
#define BLOC_MAGIC "BLOC"
#endif

typedef struct bmController bmControl;
//!< imported methods of a bloc controller (paging HAL)
struct bmImport {
  void (*lock)();    //!< locks the paging controller
  void (*unlock)();  //!< unlock it
  void (*give)(void *pos,int size,int attr);  //!< gives pages back
  void (*take)(void *pos,int size,int attr);  //!< obtain pages
  void (*chck)(void *pos);  //!< check if a page is present or not
}; 


//! Bloc memory object Controller
struct bmController {
  moObject *mo;    //!< controlled memory object
  lzObject *lost;  //!< LostZone controller used for blocs
  struct bmImport import; //!< imported methods
  void(*size)(bmControl *me,int *total,int *max); 
  void*(*new)(bmControl *me,int size);
  void(*free)(bmControl *me,void *pos);
  void*(*alnew)(bmControl *me,int size,...);
  bmControl *up;  //!< super-object
  /*!< the super-allocator is used to get system zones of the current 
   * memory object (i.e. its *LOST* controller, etc.) it must be known
   * in order to release such memory blocs when the current object is 
   * destroyed.
   */
};

#define BMI_REGISTER KMEM_USED

//! parameters used for BLOCMAN objects creation
typedef struct bmInit {
  void *base;  //!< logical base address of controlled memory
  /*!< you should first use paging services to get a virtual memory area
   *   to control ;)
   */
  int size;    //!< bytesize of controlled memory
  bmControl *bm;//!< super-allocator
  /*!< the Super-Allocator is a memory allocator that complies the 
   *  Blocman Control interface which will be used to allocate the 
   *  internal structure needed to create the BLOC memory object
   *
   *  if none is provided, Extended System Heap is used instead.
   */
#ifdef __BLOCMAN_USES_KALLOC
  kmemProp flags; //!< unused
#endif
  struct bmImport *import;
  /*!< controls page table access. 
   *   if none is given, the _defaultImports are used instead, which
   *   calls "GIVE" method on the blocmanPagingClient.
   */
} bmInit;

//! header for an allocated bloc
typedef struct bmHead {
  kid32 magic;
  int size;
  char data[0];
} bmHead;

// generic methods
moObject *bmNew(moClass *_class,bmInit *params);
moKill bmKill;
moFind bmFind;
moHandler bmMan;

typedef void* (alnew_type)(bmControl *me,int size,...);
#endif
