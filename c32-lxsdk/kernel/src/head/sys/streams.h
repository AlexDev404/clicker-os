/*****************************************************
 ** Data Stream Support                             **
 **-------------------------------------------------**
 ** A Data Stream is an abstraction that binds two  **
 ** endpoints and allow them to swap pages. A stream**
 ** is asymetric: it has a writing endpoint and a   **
 ** reading endpoint.                               **
 *****************************************************/
#ifndef __SYS_STREAMS_H
#define __SYS_STREAMS_H

#include <mem/paging.h>
#include <mem/memmap.h>
#include <sys/ports.h>

enum ksBoxStatus {
  KSBOX_HASRECEIVER=1,
  KSBOX_HASEMITTER=2,
  KSBOX_STALLED=4,      //!< the emitter is waiting for more free pages.
  KSBOX_NODATA=8,       //!< the receiver is waiting for more data pages.
};

enum ksMessages {
  KSTR_CXREQUEST=SYSTEM_MESSAGE_STREAM|1,
  KSTR_CXACK,
  KSTR_CXRESET,
  /* the pool state has been updated */
  KSTR_POOLSTATE=SYSTEM_MESSAGE_STREAM|0x11,

};

enum ksModes {
    KS_BUILDING=0, //!< if we want to attach to existing vaddr.
    KS_READER=1,
    KS_WRITER=2,
    KS_INVALID=3,
};

enum ksOwner {
  KS_KERNELOWNED,
  KS_USEROWNED,
};


//! the emitter box
/*! \pre
 *                    v sread       v swrite
 *  [ . . . . . . . . # # # # # # # . . ]
 * the 'readable' portion spans [sread,eread[
 * the 'writable' portion spans [swrite,swrite+writable[
 * sread==eread thus means nothing to be read 
 * writable==0  thus means no place to write.
 */
typedef struct ksBox {
  kMutex changing;   //!< just make sure nothing odd occurs, right ?
  mmPages_t size;    //!< how many pages are we playing with ?
  unsigned sread;        //!< data to be read (index in pages[])
  unsigned swrite;       //!< pages available for writing new data.
  unsigned eread;        //!< how far can we retrieve data to be read.
  unsigned writable; //!< on how many page can we write ?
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
  pgAttributes pgattr;
} ksWin;

int ksCheck  (ksBox *box, ksWin *rwin, mmPages_t nb);
kStatus  ksWaitFor(ksBox *box, ksWin *rwin, mmPages_t nb);
int ksDismiss(ksBox *box, ksWin *rwin, mmPages_t nb);
kStatus  ksSubmit (ksBox *box, ksWin *swin, mmPages_t nb);
int ksPrepare(ksBox *box, ksWin *swin, mmPages_t advance, mmPages_t nb);

ksBox* ksCreateBox(mmPages_t poolsize);
ksWin* ksCreateWindow(mmPages_t winsize, enum ksOwner);
kStatus ksAttachReader(ksWin* win, ksBox *box,kPort port);
kStatus ksAttachWriter(ksWin* win, ksBox *box,kPort port);

extern struct moClass moStreamWindowClass;
#endif
