//#include "kmod.h"
#include "coff.h"
#include "list.h"

typedef struct external_filehdr CFhead;

#ifndef __coff_specific__
//! Informations to be stored about a coff section
typedef struct coffSectionInfo {
  ulong size;   
  ulong base; //!< base adress of this section.
  void *data; //!< pointer to the loaded-data of this section.
  SCNHDR *coff; //!< the full COFF section header ;)
  koList *relocs;
  ulong nbreloc;
  int scnno; //!< for the fun, section number.
} coffSectionInfo;

#define INVALID_ADDR 0xFFFFFFFFL

typedef struct cst {
  char *name; //!< the extracted symbol name
  ulong addr; //!< the virtual address of this symbol 
  /*! for address symbols, the base address of the section is added at
   *  symbols loading.
   */
  //  int scnno;
} coffSymTable;
 

// Summarize complementary information of the COFF file.
// This will be used to produce a .KOFF file. (looks quite
// much like a.out format ;-)
typedef struct coffsummary {
  ulong location;        // desired (& set) location
  ulong entry;           // position of _start label

  ushort nbSections;
  ulong *sectionsBase;   // table of section base (useful for calculating symbols address)

  coffSectionInfo *text;
  coffSectionInfo *data;
  coffSectionInfo *bss;
  coffSectionInfo *link;
  coffSymTable *symbols;

  int nbsymbols;

  ulong init;
  ulong reset;

  CFhead coffhead; // the initial header.

} coffsummary;
#endif


//extern const char *sys_errlist[];
extern int errno;

FILE *coff_open(char *name);
struct summary *coff_analyse(FILE *f);
