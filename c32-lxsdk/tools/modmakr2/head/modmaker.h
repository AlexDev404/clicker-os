#include "global.h"
#include <file/kmod.h>
#ifdef __USING_COFF__
#include "coff2sfs.h"
#else
#ifdef __USING_ELF__
#include "elf2sfs.h"
#else
#error "unrecognized input format (either __USING_COFF__ or __USING_ELF__ should be declared)"
#endif
#endif

#include "list.h"

//typedef struct external_filehdr CFhead;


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

  ulong init;
  ulong reset;

  koList *unresolved;
  ulong autoimport;
} summary;



//extern const char *sys_errlist[];
extern int errno;


/** the namespace tree component. we'll use it to push our names in order
 *  before the import symbols list is built up.
 */
typedef struct nstree {
  char *name;
  struct nstree *next;
  struct nstree *subs;
  koList *symbols;
} nstree;



#ifndef __KDSDEF_H

typedef struct kdefServer {
    char *server_name;
    char *service_name;
  void *private;        //!< private datas
  int (*open)();
  int (*close)();
  int (*respawn)();
  void *wk;
  void *slp;
  void *imps; //!< all the implementations
  /*!< it must be ended by a "empty implementation" (one with the
   *   symbolic name being NULL and having 0 methods)
   */
  char *queue_name;
  void **queue_target;
  char *thread_name;
  void **thread_target;
} kdefServer;

#endif

#define writeError() error("error writing output file")
#define readError() error("error reading input file")


