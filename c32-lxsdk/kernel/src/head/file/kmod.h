/* version history :
   1.0 : initial KMOD file format.
   1.1 : "init" & "reset" functions support
   1.2 : .link section loaded behind .bss instead of overlapping
   1.3 : server structure modified to support asynchronous servers.
         these entries should not be used if the module is KERNAL type.
*/

#ifndef __KMOD_H
#define __KMOD_H

#include <file/sfs.h>

#define KMOD_VERSION_MAJOR 1
#define KMOD_VERSION_MINOR 3
#define KMOD_VERSION2_MAJOR 2
#define KMOD_VERSION2_MINOR 0

//! types de modules
typedef enum modType {
  MOD_INVALID,       //!< invalid type.
  MOD_KERNAL,        //!< extension du microkernel
  MOD_SYSTEM,        //!< processus-système (swap, modloader...)
  MOD_INTERMEDIATE,  //!< device & communicators
  MOD_ENDLEVEL,      //!< espace d'adressage séparé.
} modType;

typedef struct modHeader {
  char name[16];         //!< asciiz module name
  int :8;
  byte vermaj;           //!< version - major (du format)
  byte vermin;           //!< version - minor
  byte type;          

  ulong target;  //!< recommanded load-target.
  ulong runsize; //!< .text + .data + .bss
  int :32;
  sfs_offset body;     //!< body (.text & .data) offset in file.
  ulong bodysz;   //!< taille du module "utile"
  sfs_offset reloc;   //!< file offset for relocation informations
  int nbrelocs;


} modHeader;

#define MODHSZ sizeof(modHeader)

#define OFFSET_BITSIZE 12
#define KMOD_RELOC_ENDOFLIST 0 
#define KMOD_RELOC_RELATIVE 0x800
#define PACKED __attribute__((packed))
//! an relocation entry for automatic importation
/*! watch out! this relocation information is *at the target address* and
 *  the offset is sharing a dword with the 'next' pointer.
 *  offset value of 0x800 means the target was a *IP-relative* branch.
 */
struct kmodXReloc {
  int offset: OFFSET_BITSIZE PACKED; 
  int next: 32 - OFFSET_BITSIZE PACKED;
} PACKED;
#define MOD_INIT_OFFSET 20
#define MOD_RESET_OFFSET 24
/* -- the magic names depend on the ABI of the target system and 
 *    are no part of the system itself !
 
 #define MOD_INIT_MAGIC "_init"
 #define MOD_RESET_MAGIC "_reset"
 #define MOD_INIT_OFFSET 20
 #define MOD_RESET_OFFSET 24
*/


#endif
