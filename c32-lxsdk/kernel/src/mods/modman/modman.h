
typedef struct kdsModLoadMsg {
  char name[0];
} kdsModLoadMsg;


typedef struct SFSdirentry {
  int _class;
  char name[8];
  int pos;
  int size;
} SFSdirentry;

#define WORD(a,b,c,d) a+(b+(c+d*256)*256)*256
enum modmanCodes { MM_NONE,MM_LOAD,MM_REMOVE,MM_INFOS};
