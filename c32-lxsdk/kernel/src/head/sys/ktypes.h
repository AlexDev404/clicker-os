/******************************************************************/
/*! \file                                                         * 
 * \brief Definitions of everywhere-used types                    * 
 **---------------------------------------------------------------* 
 ** defines types such as version, status, identifier, etc.       * 
 **---------------------------------------------------------------* 
 ** Initial Release 25/8/00 (Pype)                                * 
 ** Last Debug      -nope-                                        * 
 ** Last Change :                                                 *
 **   14.07.03 (Pype) : removed deprectated sysObject             *  
 **   29.12.03 (Pype) : importing vaddr_t, l2a and a2l definitions*
 ******************************************************************/

#ifndef __KTYPES_H
#define __KTYPES_H

#ifndef __NO_BASIC_TYPES__
#define size_t int

/* ===================================================================
     machine types (assumes an INT is a 32bits value).
   ===================================================================*/
typedef unsigned int dword;
typedef unsigned short int word;
typedef unsigned char byte;
#ifndef __NO_STD_TYPES__
typedef unsigned long ulong;
typedef unsigned short ushort;
#endif
#endif

//! status (result) of an operation
/*! this type is used to define whether the call has been sucessful
 *  or not. 
 *  It is not mandatory to explicitly check that fct()==SUCCESS: 
 *  any non-null return value can be assumed as a success.
 */
typedef int kStatus;
#define FAIL 0
#define SUCCESS 1

#define MIN(x,y) ((x)<(y))?(x):(y)
#define MAX(x,y) ((x)>(y))?(x):(y)

//! a version number
/*! \see mkVersion() to build the version number.
 */
typedef struct kversion{
  byte major; //!< major version
  byte minor; //!< minor version
} version;

//! builds up a version number
#define mkVersion(maj,min) {maj,min}



//! 32 bits magic identificator.
/*! for convenience, we can view it as a byte array or as an int.
 *  \see id(...) to create kid32 out of separated characters.
 *  \see kidStrToId(str) for translation purposes.
 */
typedef union kid32 {
  char name[4]; //!< byte array view of the identificator
  dword id; //!< numeric view of the identificator
} kid32;

//! builds a kid32 from separated characters
#define mk_kid32(c1,c2,c3,c4) (c1+(c2+(c3+c4*256)*256)*256)

//! convert a char[4] to an int using a KID32
#define kidStrToId(str) ((kid32){name:str}).id


#define PG_SIZE 4096

#define offsetof(type,field) ((unsigned)(&(((type*)0)->field)))


//! IA_32 specific far pointers. 
typedef struct farptr {
  dword off;
  word segment;
} farptr;

//! structure of a message in a MessageQueue.
struct kMsg {
  int code;   //!< message identifying code
  void *data[3];  //!< auxiliary datas
};

struct _Msg {
  unsigned code;
  unsigned data[3];
};

typedef unsigned kPort;
//! a process identifier
/*! This can actually identify either a single process or a group of
 *  processes according to the value of KPID_MODEMASK.
 */
typedef enum kPid{
  KPID_EMPTY=    0x00000000, //!< pid 0 is reserved for void group.
  KPID_PIDMASK = 0x0fffffff,
  KPID_MODEMASK= 0xf0000000, //!< what kind of group is this ?
  KPID_SINGLE  = 0x00000000, //!< mode0 : single proces
  KPID_GROUP   = 0x10000000, //!< legacy group (a set of pid)
  KPID_EXCLUDE = 0x20000000, //!< include all processes but PIDMASK&x
  KPID_FAMILY  = 0x30000000, //!< include PIDMASK&x and all its childs
  KPID_CURSED  = 0x40000000, //!< all but PIDMASK&x and all its childs
} kPid;


//! an entry in the auto-init table
typedef struct kInitSlot {
  char *modname;      //!< name of the initialized module (for display)
  int priority;       //!< when will we initialize it in the sequence
  kStatus (*init)(int id);  //!< initialisation routine
  /*!< if this function does not return SUCCESS, kernel initialisation will
    abort with an error message. */
  kStatus (*check)();       //!< self-test routine
  /*!< if this field is not NULL, a FAIL return of the test routine will
   *  abort the kernel initialisation. */
} kInitSlot;


//! initialisation priority.
/*! every initializor receives a priority that is made of STAGEx|SUBSTAGE.
 *  where 'substage' is a modifier to help ordering things within a single
 *  stage.
 */
enum modInitPriority {
  INIT_ASM=0,
  INIT_CORE=1,
  INIT_MEM=2,
  INIT_MISC=3,
  INIT_USES=4,
  INIT_MODS=8,
  //! very-early initialization of the kernel display features.
  /*! initializors running at this stage will *not* have access to any
   *  of the display functions because display is initialized at stage 0
   *  at the end of INIT_STAGE0, kprint() will be available.
   */
  INIT_STAGE0=0x00,

  //! initializes basic memory management
  /*! starts the clock and hardware debugging components, plus low-level
   *  memory services like LostZone and MemoryMap components. 
   *  kalloc() will be available once INIT_STAGE1 is done, but only for
   *  KMEM_KERNEL memory class.
   */
  INIT_STAGE1=0x10,

  //! initializes MMU support.
  /*! the pager, descriptor tables and system heap extensions will be 
   *  available once INIT_STAGE2 is done, as well as KMEM_USER memory class.
   */
  INIT_STAGE2=0x20,

  //! initializes the KDS system.
  /*! the whole KDS subsystem (both namers and services) is initialized
   *  internal servers are started and modules from the modlist.dat are
   *  loaded.
   *  sets and lists classes from the KOLIB are now available too.
   */
  INIT_STAGE3=0x30,

  //! initializes the multithreading system.
  /*! system threads are created, the system process is set up and 
   *  the dispatcher is initialized. Once this stage has been reached, the
   *  kernel thread interface as well as the events processing engine are
   *  available.
   */
  INIT_STAGE4=0x40,

  //! launches multitasking-dependent modules.
  INIT_STAGE5=0x50,
  INIT_STAGE6=0x60, //!< undefined so far
  INIT_STAGE7=0x70, //!< undefined so far
  INIT_STAGE8=0x80, //!< undefined so far
  INIT_STAGE9=0x90, //!< undefined so far
  INIT_STAGEa=0xa0, //!< undefined so far
  INIT_STAGEb=0xb0, //!< undefined so far
  INIT_STAGEc=0xc0, //!< undefined so far
  INIT_STAGEd=0xd0, //!< undefined so far
  INIT_STAGEe=0xe0, //!< undefined so far
  INIT_STAGEf=0xf0, //!< undefined so far
  INIT_STAGEMASK=0xf0,
  INIT_AFTER=256
};

//! a virtual address as the Areas use them.
typedef dword vaddr_t;


#endif /* ktypes.h */
