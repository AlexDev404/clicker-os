#define __NO_KOLIB_RWSHARE_MACROS
#include <sys/global.h>
#include <sys/naming.h>
#include <sys/kds.h>
void clickerInit();
void kprint(char *s,...);
void* kalloc(kmemProp f, int s);
kStatus kfree(void* s);

void kAccessRead(kRWshare *s);
void kAccessWrite(kRWshare *s);
void kReleaseRead(kRWshare *s);
void kReleaseWrite(kRWshare *s);
void krwInit(kRWshare *s);

#define kprintc(c,s...) sign(s)
