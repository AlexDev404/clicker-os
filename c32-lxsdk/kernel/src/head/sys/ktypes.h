/******************************************************************/
/*! \file                                                        **
** \brief Definitions of everywhere-used types                   **
 **--------------------------------------------------------------**
 ** defines types such as version, status, identifier, etc.      **
 **--------------------------------------------------------------**
 ** Initial Release 25/8/00 (Pype)                               **
 ** Last Debug      -nope-                                       **
 ** Last Change     -nope-                                       **
 ******************************************************************/

#ifndef __KTYPES_H
#define __KTYPES_H

typedef int kStatus;
#define FAIL 0
#define SUCCESS 1


//! a version number
typedef struct kversion{
  byte major; //!< major version
  byte minor; //!< minor version
} version;
//! builds up a version number
#define mkVersion(maj,min) {maj,min}

//! 32 bits magic identificator.
/*! for convenience, we can view it as a byte array or as an int.
 */
typedef union kid32 {
  char name[4]; //!< byte array view of the identificator
  dword id; //!< numeric view of the identificator
} kid32;
//! builds a kid32 from separated characters
#define id(c1,c2,c3,c4) (c1+(c2+(c3+c4*256)*256)*256)
//! convert a char[4] to an int using a KID32
#define kidStrToId(str) ((kid32){name:str}).id

#ifdef __USE_DEPRECATED_SYS_OBJECTS__
//! structure of a system object
/*! \deprecated will disappear after LOSTZONE and MEMMAP conversion. do not use
 */
typedef struct sysObject{
  kid32 name;
  version ver;
  word _class;
  dword extra[2];
} sysObject;

//! structure of a system class
/*! \deprecated will disappear after LOSTZONE and MEMMAP conversion. do not use
 */
typedef struct sysObjectClass{
  kid32 name;
  version ver;
  word _class;
  sysObject *(*new)(struct sysObjectClass *this,void *params);
  void (*kill)(sysObject *it);
} sysObjectClass;
#endif  
typedef enum ksymClasses {
  SO_NONE,SO_DATA,SO_OBJECT,SO_CLASS
} ksymClass;

//! IA_32 specific far pointers. 
typedef struct farptr {
  dword off;
  word segment;
} farptr;

//! an entry in the auto-init table
typedef struct kInitSlot {
  char *modname;            //!< name of the initialized module (for display)
  int priority;             //!< when will we initialize it in the sequence
  kStatus (*init)(int id);  //!< initialisation routine
  /*!< if this function does not return SUCCESS, kernel initialisation will
    abort with an error message. */
  kStatus (*check)();       //!< self-test routine
  /*!< if this field is not NULL, a FAIL return of the test routine will
   *  abort the kernel initialisation. */
} kInitSlot;

enum modInitPriority {
  INIT_ASM=0,
  INIT_CORE=1,
  INIT_MEM=2,
  INIT_MISC=3,
  INIT_USES=4,
  INIT_MODS=8,
  INIT_STAGE1=0x10,
  INIT_STAGE2=0x20,
  INIT_STAGE3=0x30,
  INIT_STAGE4=0x40,
  INIT_STAGE5=0x50,
  INIT_STAGE6=0x60,
  INIT_STAGE7=0x70,
  INIT_STAGE8=0x80,
  INIT_STAGE9=0x90,
  INIT_STAGEa=0xa0,
  INIT_STAGEb=0xb0,
  INIT_STAGEc=0xc0,
  INIT_STAGEd=0xd0,
  INIT_STAGEe=0xe0,
  INIT_STAGEf=0xf0,
  INIT_STAGEMASK=0xf0,
  INIT_AFTER=256
};


#endif /* ktypes.h */
