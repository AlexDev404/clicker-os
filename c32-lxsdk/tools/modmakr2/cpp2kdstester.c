#include <stdlib.h>
#include <global.h>
struct appParams App;

char *tests[]={
  "Register__Q25ksyms3kdsPci",
  "Lookup__Q25ksyms3kdsPc",
  "update__Q25ksyms3kdsPci",
  "Register__Q25ksyms3kdsPci",
  "print__Q35ksyms25thisIsAVeryLongIdentifier4wrldv",
  "hello__Q_11_1a1b1c1d1e1f1g1h1i1j1kv",
  "fake__5spacev",
  NULL
};

main()
{
  int i;
  
  for (i=0;tests[i];i++) 
    convert(tests[i]);
}
  
