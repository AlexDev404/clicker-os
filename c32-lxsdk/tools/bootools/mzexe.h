/**
 *  this is the structure of the old msdos file header format.
 */
#define EXE_BLOCK_SIZE 512
#define EXE_PARA_SIZE 16
//! what size is the executable text ?
#define exeSize(mzexe) (((mzexe).size_div * EXE_BLOCK_SIZE) - ((mzexe).size_mod ? (EXE_BLOCK_SIZE - (mzexe).size_mod) : 0))


//! where in the file does it begin ?
#define exeWhere(mzexe) ((mzexe).header_size * EXE_PARA_SIZE)

typedef unsigned short word;

typedef word parag_t; // expresses a size in paragraphs (16 bytes)
typedef word seg_t; // gives the value of a segment
typedef word offset_t; // this is an offset

typedef struct mzexe {
  char magic[2];
  word size_mod;
  word size_div;
  word nbrelocs;
  parag_t header_size;
  parag_t min_xtra;
  parag_t max_xtra;
  seg_t ss;
  offset_t sp;
  word checksum;
  offset_t ip;
  seg_t cs;
  word reloc_table_offset;
  word overlay;
} exeHeader;

/* mz says:
 *  all segments are relative to the start of
 *  the executable in memory and this value 
 *  must be added to every segment if 
 *  relocation is done manually.
 */
//! address i
struct exe_reloc {
  offset_t offset;
  seg_t segment; 

};

typedef struct exeSummary {
  exeHeader *header; // the raw header as it comes out of the file.
  int size; // the bytesize of the text&datas
  char* raw; // we might have a reloc crossing a byte boundary :(
  int nbrelocs;
  struct exe_reloc *relocs;
} exeSummary;
  
typedef enum {FAIL,SUCCESS} kStatus;  
