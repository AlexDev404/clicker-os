/* for a disk image, magic='DISK' and entry locates the ROOT 
   those information are given in BYTES for memory-mapped 
   devices
*/
#define WORD(a,b,c,d) a+(b+(c+d*256)*256)*256
#define DISK_MAGIC WORD('D','I','S','K')

typedef struct SFSheader {
  int magic;
  int size;
  int alloc;
  int entry;
} SFSheader;

typedef struct SFSdirentry {
  int class;
  char name[8];
  int pos;
  int size;
} SFSdirentry;

typedef struct FileImage {
  SFSdirentry entry;
  char *data;
  struct FileImage *next;
} FileImage;
