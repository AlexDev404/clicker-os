/******************************************************************
 ** Describes the messages understood by memory classes          **
 **--------------------------------------------------------------**
 ** Sending a message is done through calling the HANDLER function*
 ** of the memory class. A handler should return FAIL if it did  **
 ** not recognize the message.                                   **
 **--------------------------------------------------------------**
 ** Initial Release: Pype - 17.10.00                             **
 ******************************************************************/

#ifndef __MOMSG_H
#define __MOMSG_H

//! messages classes
/*! WARNING: if you change the order of those enums, 
 *  you must also alter fields in moclass.implements.each
 */
typedef enum moMessageCode {
  MOMSG_VOID=0x00000000,    //!< "Are You Alive" message
  MOMSG_COMMAND=0x40000000, //!< a command (launch action) to the class
  MOMSG_QUERY=0x80000000,   //!< value/status request
  MOMSG_ERROR=0xC0000000    //!< error report
} moMessageCode;

//! message structure
typedef struct moMessage {
  moMessageCode code;       //!< message code (class+subcode)
  void* io;                 //!< informations exchange area pointer
} moMessage;

enum moMessageError {
  MOERR_NONE,               //!< 0 is not a valid error id.
  MOERR_PRESENT,            //!< absent object report (segment not present...)
  MOERR_PAGE,               //!< page fault report (pg not present)
  MOERR_TABLE,              //!< table fault report (tbl not present)
  MOERR_PROTECTED,          //!< protection violation report (no user-level access)
  MOERR_NOWRITE,            //!< writing to a read-only object
  MOERR_LOCKED,             //!< page locked against both read&write.
  MOERRCOUNT
};

enum moMessageCommand {
  MOCMD_NONE,       //! 0 is not a valid command id.
  MOCMD_ZEROPAGE,   //!< (Zero) page initialisation request
  MOCMD_COPYPAGE,   //!< Virtual copy request
  MOCMD_CLONE,      //!< Class cloning request (when instanciating a reference)
  MOCMD_WELCOMESPACE, //!< Class importing request (when duplicating space)
  MOCMD_PREPARESPACE, //!< serializes an object and prepares for cloning
  MOCMD_RESTORE,      //!< ask the class to recreate an object from a moSerialized
  MOCMD_TERMINATE,  //!< release an object to destroy the address space.
  /*!< the message data contains the 'area' of the object to be destroyed */

  MOCMD_INITDONE,   //!< tell an object the 'initialization' state can be left
  /*!< this message is useful for objects that must be created before some
   *   data can be loaded in an address space but that need to change their
   *   properties before user-level threads are started.
   */

  MOCMD_SWAPIN,     //!< get back a page that lies on disk.
  MOCMDCOUNT
};

enum moMessageQuery {
  MOQRY_NONE,               //! 0 is not a valid query id.
  MOQRY_NBOBJECTS,          //!< how many objects in the class ?
  MOQRY_PRIVILEGE,          //!< query object privilege level
  MOQRY_NBALIAS,            //!< query amount of aliases for an object
  MOQRYCOUNT
};

//! extract the message type
#define MOMSG_TYPE(m) ((m.code) & MOMSG_ERROR)
#define MOMSG_TYPE_I(m) ((m.code) >> 30)

//! extracts the message's code
#define MOMSG_CODE(m) ((m.code) & ~MOMSG_ERROR)

#define MOERR(code,io) (moMessage){MOMSG_ERROR|MOERR_##code,(void*)io}
#define MOCMD(code,io) (moMessage){MOMSG_COMMAND|MOCMD_##code,(void*)io}
#define MOQRY(code,io) (moMessage){MOMSG_QUERY|MOQRY_##code,(void*)io}

//!< capture of the address space state before the fork occurs.
/*!< this is the argument passed to MOCMD_PREPARESPACE, with
 *   'args' carrying informations like the copy mode on the 'call'
 *   side.
 *   Once the fork occured, passing the structure back in a 
 *   MOCMD_WELCOMESPACE message should be enough to revive the
 *   memory object.
 *   The 'args' pointer will be set to a KMEM_KERNEL allocated
 *   structure of the 'right size' by the moclass which stores
 *   every object-specific state that should be preserved across
 *   the clone process.
 *   It behave much like an 'init' structure passed to create the
 *   object (except that here the object needs to match some 
 *   vaddr constraints too :)
 */
typedef struct moSerialized {
  char *classname;
  vaddr_t base;
  dword size;
  void *args;
} moSerialized;

#define MO_DESERIALIZED_SINGLETON_MAGIC (char*)(unsigned)0xde5e12ea1
#define MO_DISCARDED_MAGIC (char*)(unsigned)0xd15ca12d

//!< arguments passed to a MOCMD_IMPORT message.
struct moImportMessage {
  union pgEntry *direntry; //!< the page directory entry to be updated
  struct pgTableNfo *nfoentry; //!< additionnal informations to be updated
  struct pgSpace *space; //!< the new space descriptor
  int copymode;
};

struct moFaultReportMessage {
  vaddr_t addr;
  union pgEntry *pde;
  union pgEntry *pte;
};
#endif /* momsg.h */
