@plugin "symbols.pl"
#include <sys/global.h>
symbols "kernel";

/* compare method for numeric keys */


group "koLib.compare" {
  int export("int") setIntCompare(void* key1, void* key2)
    {
      return (*(int*)key1) - (*(int*)key2);
    }

  int export("word") setWordCompare(void* key1, void* key2)
    {
      return (*(word*)key1) - (*(word*)key2);
    }
  int export("byte") setByteCompare(void* key1, void* key2)
    {
      return (*(byte*)key1) - (*(byte*)key2);
    }

  /* compare method for "regular" strings */
  int export("string") setStrCompare(void* key1, void* key2)
    {
      char *c1,*c2;
      for (c1=(char*) key1,c2=(char*) key2;*c1 && *c1==*c2;c1++,c2++);
      return (*c1)-(*c2);
    }
}
