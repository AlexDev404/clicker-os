/*****************************************************************************
 ** Default user program framework                                          **
 **-------------------------------------------------------------------------**
 ** This class requires an a-priori knowledge of the amount of space that   **
 ** must be reserved for the program (in both code and data sections), but  **
 ** it will ensure that code section is not writable and data sections is   **
 ** not executable with flat 32 bits addresses.                             **
 **-------------------------------------------------------------------------**
 ** Initial release : pype - 03.04.01                                       **
 ****************************************************************************/
#ifndef __MEM_PROG_H
#define __MEM_PROG_H

#include <mem/moclass.h>
#include <sys/kalloc.h>
#include <mem/pgareas.h>
#include <mem/memmap.h>   // for mmPages_t

#define PROG_MAGIC "prog"
#define PROG_AUTOALLOC (vaddr_t)-1

//! parameters for new program initialisation
typedef struct progInit {
  mmPages_t csize; //!< size of the .text section
  mmPages_t wsize; //!< program work space (code, data, heap, stacks)
  mmPages_t asize; //!< program access space (work space + library, files ...)
  mmPages_t psize;  //!< program initial size (code, data, bss)
  vaddr_t base; //!< target address space (or PROG_AUTOALLOC)
  word ldt;   //!< Local descriptor table for selectors registering
  byte dpl;   //!< Privilege level for this program
  byte flags; //!< complementary informations (NYU)
} progInit;

typedef struct progClass {
  moClass _;
} progClass;

//------------------------------------------------------------------------
//! structure of a program controller.
/*! this controller is intended to be stored in a process resource slot
 *  and provides a page cluster for other classes
 *///---------------------------------------------------------------------
typedef struct progObject {
  progClass *_class;
  word codesel,datasel;
  pgAreaInfo *area;
  vaddr_t base;
  vaddr_t codeend; //!< define the highest address of code class
  /*!< this address will be used by page handler to initialise page 
   * properties when kernel request a new page (like write acces)
   */
  vaddr_t limit;              //!< extension of the program addressable space.
  struct progExtensions *ext; //!< reserved for future use ...
  moObject work;              //!< the memory pool for this program.
} progObject;

struct progExtensions{
};

#endif
