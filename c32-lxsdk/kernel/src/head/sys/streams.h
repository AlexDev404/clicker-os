/*****************************************************
 ** Data Stream Support                             **
 **-------------------------------------------------**
 ** A Data Stream is an abstraction that binds two  **
 ** endpoints and allow them to swap pages. A stream**
 ** is asymetric: it has a writing endpoint and a   **
 ** reading endpoint.                               **
 *****************************************************/

#include <mem/paging.h>
#include <mem/memmap.h>
#include <sys/ports.h>

enum ksBoxStatus {
  KSBOX_HASRECEIVER=1,
  KSBOX_HASEMITTER=2,
  KSBOX_STALLED=4,      //!< the emitter is waiting for more free pages.
  KSBOX_NODATA=8,       //!< the receiver is waiting for more data pages.
};

//! the emitter box
/*! \pre
 *                    v sread       v swrite
 *  [ . . . . . . . . # # # # # # # . . ]
 */
typedef struct ksBox {
  kMutex changing;   //!< just make sure nothing odd occurs, right ?
  mmPages_t size;    //!< how many pages are we playing with ?
  unsigned sread;        //!< data to be read (index in pages[])
  unsigned swrite;       //!< pages available for writing new data.
  unsigned eread;        //!< how far can we retrieve data to be read.
  unsigned status;
  kPort emitter,receiver;
  mmAddr_t *pages;   //!< points to an array holding all the pages
} ksBox;

//! the transcieving window
typedef struct ksWin {
  ksBox *pages;     //!< point to an array holding all the pages
  kProcess *owner;
  vaddr_t vaddr;    //!< where in this address space does the writing window stand
  unsigned size;    //!< how much pages do we have in the window
  unsigned mapped;     //!< and how much are currently valid.
} ksWin;

