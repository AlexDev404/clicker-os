//#ifdef __DEBUG__
#include "debugram.h"
//#endif
#include "rule.h"
//#include "keyword.h"
#include "sr.h"

typedef struct fileslist{
  char *filename;
  struct fileslist *next;
} fileslist;

extern fileslist *toCompile;
