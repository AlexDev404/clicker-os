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
  MOD_LOADING=0,
  MOD_INVALID=0,     //!< invalid type.
  MOD_KERNAL,        //!< extension du microkernel
  MOD_SYSTEM,        //!< processus-syst,Ah(Bme (swap, modloader...)
  MOD_INTERMEDIATE,  //!< device & communicators
  MOD_ENDLEVEL,      //!< espace d'adressage s,Ai(Bpar,Ai(B.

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

//! extended information within the mod header.
/*! such information are pasted after the modHeader structure.
 *  the rest of the file will load from the modHeader.body offset, so
 *  everything is just fine ;)
 */
struct kmodExtension {
  ulong magic;
  ulong size;
  char data[0];
};

#define KMOD_MANDATORY_EXTENSION 0x80000000
#define kmodExtensionMustSupport(kext) ((kext)->size & KMOD_MANDATORY_EXTENSION)

/*! this extension holds plain text that is intended to help the human
 *  user to use this module properly
 */
#define KEXT_HELP_MAGIC WORD('H','E','L','P')
/*! this extension holds plain text that should be displayed on screen
 *  when the module is loaded in memory
 */
#define KEXT_INFO_MAGIC WORD('I','N','F','O')
/*! this extension holds a list of 0-terminated strings identifying the
 *  other modules that should be loaded prior to the current one. This
 *  should help building packages of modules.
 */
#define KEXT_MDEP_MAGIC WORD('M','D','E','P')

#endif
