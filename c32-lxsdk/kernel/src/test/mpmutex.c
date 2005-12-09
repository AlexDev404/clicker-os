#define __MULTIPROCESSORS_SUPPORT__
#include <sys/global.h>
#include <sys/mutex.h>

kMutex m;
char buffer[256];

void volatile print(char *s)
{
   int i;
   for (i=0;*s;s++,i++) buffer[i]=*s;
   buffer[i]=0;
}

main()
{
   kSysLock(&m);
   print("hello");
   kSysUnlock(&m);
}
