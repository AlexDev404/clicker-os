#error "deprecated : include <file/kmod> instead ..."


#ifndef __KMOD_H
#define __KMOD_H

#define KMOD_VERSION_MAJOR 2
#define KMOD_VERSION_MINOR 0

#define PACKED __attribute__((packed))

#define SFS_KERNEL_MAGIC 0x6e72654b        // "Kern"
#define SFS_MODULE_MAGIC 0x646f6d4b        // "Kmod"
#define SFS_DSKIMG_MAGIC 0x6b736944        // "Disk"

#define OFFSET_BITSIZE 12


//! Small FileSystem Header
typedef struct sfsHeader {
  ulong magic;           //!< Clicker File Magic Signature
  ulong lsize;           //!< total amount of bytes to read
  ulong alloc;           //!< total amount of bytes to allocate
  ulong entry;           //!< logical entry-point
} sfsHeader;

typedef struct modHeader {
  char name[16];         //!< asciiz module name
  int :8;
  byte vermaj;           //!< version - major (du format)
  byte vermin;           //!< version - minor
  byte type;          

  ulong target;  //!< recommanded load-target.
  ulong runsize; //!< .text + .data + .bss
  int :32;
  ulong body;     //!< body (.text & .data) offset in file.
  ulong bodysz;   //!< taille du module "utile"
  ulong reloc;   //!< file offset for relocation informations
  int nbrelocs;


} modHeader;

#define SFSHSZ sizeof(sfsHeader)
#define MODHSZ sizeof(modHeader)

/*typedef struct modReloc {
  void *data[0];
  } modReloc;*/

#define MOD_INIT_MAGIC "_init"
#define MOD_RESET_MAGIC "_reset"
#define MOD_INIT_OFFSET 20
#define MOD_RESET_OFFSET 24


/*! WARNING: this _must_ reflect the structure used in the kernel !*/
typedef struct kdefModule {
  char magic[4];
  ulong svc;
  ulong syms;
  ulong srv;
  ulong clients;
  ulong init; // here will come the _init() address
  ulong reset; // and here will come the _reset() address
  ulong autosyms;
} kdefModule;


struct kmodXReloc {
  int offset: OFFSET_BITSIZE PACKED; 
  int next: 32 - OFFSET_BITSIZE PACKED;
} PACKED;


#endif
