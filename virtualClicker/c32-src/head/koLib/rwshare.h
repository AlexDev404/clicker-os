#ifndef __KOLIB_RWSHARE_H
#define __KOLIB_RWSHARE_H
#include <koLib/share.h>

typedef struct rwStatus kRWshare;
#define kAccessRead(x) if (x) (x)->_class->readProlog(x)
#define kReleaseRead(x) if (x) (x)->_class->readEpilog(x)
#define kAccessWrite(x) if (x) (x)->_class->writeProlog(x)
#define kReleaseWrite(x) if (x) (x)->_class->writeEpilog(x)
#define krwInit(x) rwsInit(x)
#endif
