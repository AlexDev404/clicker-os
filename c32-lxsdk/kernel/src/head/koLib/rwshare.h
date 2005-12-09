#ifndef __KOLIB_RWSHARE_H
#define __KOLIB_RWSHARE_H
#include <koLib/share.h>
#ifndef __MODULE__
#ifndef __KERNEL_API
void rwsInit(struct rwStatus *rws);
void rwsCtor(struct rwStatus *rws);
#endif
#endif
typedef struct rwStatus kRWshare;
#ifndef __NO_KOLIB_RWSHARE_MACROS
#define kAccessRead(x) if (x) (x)->_class->readProlog(x)
#define kReleaseRead(x) if (x) (x)->_class->readEpilog(x)
#define kAccessWrite(x) if (x) (x)->_class->writeProlog(x)
#define kReleaseWrite(x) if (x) (x)->_class->writeEpilog(x)
#define krwInit(x) rwsCtor(x)
#endif
#endif
