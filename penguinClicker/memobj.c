#include <sys/global.h>
#include <sys/debug.h>
#include <sys/display.h>

int moCompare(void *key1, void *key2)
{
  enter(DBMEM,"mo::Compare");
  sign(KERROR "attempt to use a non-implemented function\n");
  fatal(NULL);
}

void moSetKey(void *dst, void *key)
{
  enter(DBMEM,"mo::SetKey");
  sign(KERROR "attempt to use a non-implemented function\n");
  fatal(NULL);
}
