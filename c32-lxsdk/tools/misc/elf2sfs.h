/************************************************************************
 ** the CoffMaker                                                      **
 **--------------------------------------------------------------------**
 ** This file is a part of the SOS package and cannot be distributed   **
 ** without the whole package                                          **
 ***********************************************************************/

//#include <stdio.h>
#include "elf.h"
#include "global.h"
#ifdef __NO_STD_TYPES__
#ifndef ulong
  typedef unsigned short int ushort;
  typedef unsigned long int ulong;
#endif
#endif
/*
  typedef struct external_scnhdr SCNHDR;
  typedef struct external_filehdr FILHDR;
*/
// Header for a SFS - file many type of file may be such defined.
// this header just identify the file class and gives informations
// to map it properly in memory (space to allocate, etc.)
//
// The "Logical entry point" may be interpreted many different ways
// by the different classes (i.e. eip for an executable, root direc-
//-tory for a disk image,etc.)

#define SFS_KERNEL_MAGIC 0x6e72654b        // "Kern" entry = _start()
#define SFS_MODULE_MAGIC 0x646f6d4b        // "Kmod" entry = _init()
#define SFS_DSKIMG_MAGIC 0x6b736944        // "Disk" entry = ROOT:/

struct sfsheader {
  ulong magic;           // Clicker File Magic Signature
  ulong lsize;           // total amount of bytes to read
  ulong alloc;           // total amount of bytes to allocate
  ulong entry;           // logical entry-point
};


typedef struct elfsection{
  Elf32_Phdr header;
  struct elfsection *next;
} elfsection;

typedef struct elfimage{
  FILE *file;
  Elf32_Ehdr *head;
  Elf32_Phdr *prog;
  elfsection *sect;
} elfimage;

#define ER_OK           0x00
#define ER_WRONG_HEADER 0x10
#define ER_WRONG_OPTHDR 0x20

#define ER_MAGIC  1
#define ER_NO_SECTIONS   2
#define ER_UNKNOWN_FLAGS 3
#define ER_BADMACHINE 4
#define ER_BADCLASS 5
#define ER_VERSION 6
