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

#include <mem/memobj.h>
#include <sys/kalloc.h>


//! parameters for new program initialisation
typedef struct progInit {
  int csize; //!< size of the .text section (in pages)
  int wsize; //!< program work space (code, data, heap, stacks in pages)
  int asize; //!< program access space (work space + library, files ... in pages)
  int psize; //!< program initial size (code, data, bss in pages)
  dword base; //!< target address space (-1 autolocate - NYA)
  word ldt;     //!< Local descriptor table for selectors registering
  byte dpl;    //!< Privilege level for this program
  byte flags;  //!< complementary informations (NYU)
} progInit;

//------------------------------------------------------------------------
//! structure of a program controller.
/*! this controller is intended to be stored in a process resource slot
 *  and provides a page cluster for other classes
 *///---------------------------------------------------------------------
typedef struct progController {
  moObject *mo;
  word codesel,datasel;
  int codeend; //!< define the highest address of code class
  /*!< this address will be used by page handler to initialise page 
   * properties when kernel request a new page (like write acces)
   */
  int limit; //!< extension of the program addressable space.
  struct pgCluster* work; //!< local pages allocator
  /*!< the page cluster can be used by other class that will create 
   *  objects in the "work" space of the process (like stacks, etc.)
   */
  struct progExtensions *ext; //!< reserved for future use ...
} progController;

struct progExtensions{
};

#endif
