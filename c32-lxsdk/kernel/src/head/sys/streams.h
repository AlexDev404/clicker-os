/*****************************************************
 ** Data Stream Support                             **
 **-------------------------------------------------**
 ** A Data Stream is an abstraction that binds two  **
 ** endpoints and allow them to swap pages. A stream**
 ** is asymetric: it has a writing endpoint and a   **
 ** reading endpoint.                               **
 *****************************************************/


//! the structure of a stream.
/*! note that in order to create a stream, we also need to allocate virtual
 *  memory from some pool (e.g. user area) and a collection of physical pages
 */
typedef struct kStream {
  kPort reader;
  kPort writer;

  unsigned nextread;
  unsigned nextwrite;
  
  mmPages_t nbpages;
  vaddr_t writer;
  vaddr_t reader;

  //! pointer to user-exported memory 
  struct kStreamStatus *stat;
  //! pointer to user-controlled memory
  struct kStreamControl *ctl;
  mmAddr_t pool[0];
};


//! requests memory to be prepared
/*! the user process will call this when it wants to use directly stream
 *  memory to write the message. A certain amount of physical pages are
 *  selected and they're mapped in the caller's address space.
 */
void ksPrepare(mmPages_t npages);


//! deliver a collection of pages to the reader
/*! the writer process will call this after it has _prepare_d a message
 *  and wants it transmitted over the stream.
 *  Consumed pages will be replaced by 'fresh' pages if some are still
 *  available.
 */
void ksTransmit(mmPages_t npages);

//! deliver a collection of user pages to the reader
/*! this is intended to transmit information that the caller already
 *  has available somewhere in its address space straight to the 
 *  reader process. 
 *  
 */
void ksDeliver(mmPages_t npages, vaddr_t from);
