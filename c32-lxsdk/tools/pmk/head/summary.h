#include <list.h>

//! Informations to be stored about a coff section
typedef struct SectionInfo {
  char *name;
  ulong size;   
  ulong base; //!< base adress of this section.
  void *data; //!< pointer to the loaded-data of this section.
  koList *relocs;
  ulong nbreloc;
  _bin_SectionHeader *header;
#ifdef __ADDITIONNAL_POINTER
  _bin_SectionHeader *__ADDITIONNAL_POINTER;
#endif
  int scnno;  //!< which section number ?
} SectionInfo;

#define INVALID_ADDR 0xFFFFFFFFL
#define SECTION_ADDR 0xFFFFFFFEL

typedef struct SymTable {
  char *name; //! the name of the symbol
  ulong addr; //! its address (if any)
  int fromsection; //! the section it belongs to
  ulong relocs; //! references to the symbol if it's an external one.
} SymTable; 
 

// Summarize complementary information of the  file.
// This will be used to produce a .KOFF file. (looks quite
// much like a.out format ;-)
typedef struct summary {
  ulong location;        // desired (& set) location
  ulong entry;           // position of _start label

  ushort nbSections;
  ulong *sectionsBase;   // table of section base (useful for calculating symbols address)

  SectionInfo *text;
  SectionInfo *data;
  SectionInfo *bss;
  SectionInfo *link;
  SymTable *symbols;
  unsigned nbsymbols;

  ulong init;
  ulong reset;

  _binHeader* binhead;

  koList *unresolved;
  ulong autoimport;
} summary;

