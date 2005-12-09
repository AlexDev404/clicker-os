// ---- OBSOLETE -- we now use ProgramMaker ----

#include <sys/global.h>
#include <file/program.h>
#include <mem/prog.h>

typedef struct {} label;
#ifndef HEADERS_SIZE
#define HEADERS_SIZE 0
#endif
#ifndef PROGRAM_SIZE
#define PROGRAM_SIZE 0
#endif

#ifndef ENTRY_POINT
#define ENTRY_POINT 0
#endif

struct prog_entry init_table[];
struct progInit prog_init_params;


struct prog_header hdr={
   sfs:(struct sfsHeader){
	magic:SFS_PROGRAM_MAGIC,
	lsize:0,
	alloc:0,
	entry:(dword)&init_table
   },
   version:(version){
	major:PROG_VERSION_MAJOR,
	minor:PROG_VERSION_MINOR,
   },
   base : 16* 1024 * 1024,
};

extern char thread_name[];
extern char prog_name[];
struct prog_entry init_table[]={
  {PROG_MEMOBJ,{mo:{
    classname:(dword)prog_name,
    params:(dword)&prog_init_params,
    target:-1,
  }}
  },
  {PROG_LOAD,{load:{
    start: HEADERS_SIZE,
    size: PROGRAM_SIZE,
    target: 0
  }}
  },
  {PROG_THREAD,{thread:{
    template_name:(int) thread_name,
    entry_point: ENTRY_POINT,
    namelen:8,
  }}
  },
  {PROG_END},
};

struct progInit prog_init_params={
  csize: ((PROGRAM_SIZE%4096)==0)?
  (PROGRAM_SIZE/4096):
  (PROGRAM_SIZE/4096)+1,
  wsize: 1024,
  asize: 4096,
  psize: ((PROGRAM_SIZE%4096)==0)?
  (PROGRAM_SIZE/4096):
  (PROGRAM_SIZE/4096)+1,
  base: 16*1024*1024,
  ldt: 0,
  dpl: 3,
};

char thread_name[]="program";
char prog_name[]="\x4prog";
