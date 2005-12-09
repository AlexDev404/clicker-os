/******************************************************
 ** Structure of a user-program file                 **
 ******************************************************/

#ifndef __FILE_PROG_H
#define __FILE_PROG_H

#include <file/sfs.h>
#define SFS_PROGRAM_MAGIC SFS_MAGIC('P','R','O','G')
#define PROG_VERSION_MAJOR 1
#define PROG_VERSION_MINOR 1

//! structure of the program header.
/*! this structure should be located at offset 0 of the file.
 */
typedef struct prog_header {
  struct sfsHeader sfs;  //!< generic header.
  /*!< the SFS header holds the magic sequence 'PROG', the file size
   *   and the entry-point that points to the program init table.
   */
  version version; //!< file type version
  sfs_ptr base; //!< target base address of the program.
} prog_header;

enum prog_entry_type{
  PROG_END=SFS_MAGIC('-','o','k','-'),     //!< end of init table
  PROG_MEMOBJ=SFS_MAGIC('M','E','M','O'), //!< describe a memory object request.
  PROG_LOAD=SFS_MAGIC('L','O','A','D'),   //!< describe a load request
  PROG_THREAD=SFS_MAGIC('T','H','R','D'), //!< describe a thread creation request
};

struct prog_entry_thread {
  sfs_offset template_name;
  sfs_ptr entry_point;
  byte namelen;
};

//! section loading
/*! resquest binterpreter to extract file:[start .. start+size [ out of the 
 *  program file and to copy it at mem:[ base+target .. base+target+size [
 */
struct prog_entry_load {
  sfs_offset start;
  ulong size;
  sfs_ptr target;
};

//! memory object constructor call - PROG_MEMOBJ
/*! request the binterpreter to make class 'class' available in address space,
 *  to load the parameters class in a temporary location and to initialise
 *  a new memory object with that parameters.
 */
struct prog_entry_memobj {
  sfs_offset classname; //!< the first byte of the name is the length
  sfs_offset params; //!< structure that should be passed for parameters build
  sfs_ptr target; /*!< if not null, a resource slot is allocated and stores 
		   *   the memory object reference. That slot number is further
		   *   stored at @target address.
		   */
};

struct prog_entry_end {};

union prog_entry_data {
  struct prog_entry_end end;
  struct prog_entry_memobj mo;
  struct prog_entry_load load;
  struct prog_entry_thread thread;
};    

//! one entry in the program init table
typedef struct prog_entry {
  enum prog_entry_type type;
  union prog_entry_data data;
} prog_entry;

#define PRGHSZ sizeof(prog_header)
#define PRGESZ sizeof(prog_entry)




#endif
