#include "kmod.h"
#include "coff.h"
#include "list.h"

typedef struct external_filehdr CFhead;


//! Informations to be stored about a coff section
typedef struct coffSectionInfo {
  ulong size;   
  ulong base; //!< base adress of this section.
  void *data; //!< pointer to the loaded-data of this section.
  SCNHDR *coff; //!< the full COFF section header ;)
  koList *relocs;
  ulong nbreloc;
} coffSectionInfo;

#define INVALID_ADDR 0xFFFFFFFFL

typedef struct coffSymTable {
  char *name; //! the name of the symbol
  ulong addr; //! its address (if any)
  int fromsection; //! the section it belongs to
  ulong relocs; //! references to the symbol if it's an external one.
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

  ulong init;
  ulong reset;

  koList *unresolved;
  ulong autoimport;
} coffsummary;



//extern const char *sys_errlist[];
extern int errno;

FILE *coff_open(char *name);
coffsummary *coff_analyse(FILE *f);
/** the namespace tree component. we'll use it to push our names in order
 *  before the import symbols list is built up.
 */
typedef struct nstree {
  char *name;
  struct nstree *next;
  struct nstree *subs;
  koList *symbols;
} nstree;
