#include <sys/global.h>
#include <sys/naming.h>

void kprint(char *s,...)
{
  printf("kprint(\"%s\",...);",s);
}

void* kalloc(int f, int s)
{
  enter(DBMEM,"kalloc");
  return xleave(void*,calloc(1,s));
}

void kfree(void* s) {
  enter(DBMEM,"kfree");
  cfree(s);
  leave();
}

typedef struct entry {
  char *name;
  kdsBindingFlag flag;
  kdsValue value;
} entry;

#define STR(x) KDS_ATOMIC|KDSA_ALPHA, {str: x}
#define INT(x) KDS_ATOMIC|KDSA_INT, {i: x}
#define SET KDS_SET

entry symbols[]={
  {"system",SET},
  {"system.name",STR("Clicker32")},
  {"system.version",INT(0)},
  {"system.evolution",INT(3)},
  {"system.release",INT(3)},
  {""}
};

main(int argc,char *argv[])
{
 
  int i,dl,nbitems=0;
  
  dbInit();
  enter(DBMAIN,"main");

  kdsInit();
  for (i=0;*(symbols[i].name);i++) {
    sign("registering %s",symbols[i].name);
    anykey();
    kdsRegister(NULL,symbols[i].name,symbols[i].flag,symbols[i].value);
  }
  sign("all registrations performed\n");
  anykey();

  for (i=0;*(symbols[i].name);i++) {
    sign("looking up for %s",symbols[i].name);
    anykey();
    kdsLookup(NULL,symbols[i].name,NULL);
  };
  sign("now, the full test\n");
  anykey();

  kdsUpdate(NULL,"system.name",(kdsValue){str:"Clicker32 microKernel"});
  
  kdsRegister(NULL,"system.welcome",KDS_ATOMIC|KDSA_ALPHA,
	      (kdsValue){str:"hello world"});

  anykey();

  printf("Welcome to %s version %i.%i.%i\n",
	 kdsLookup(NULL,"system.name",NULL),
	 kdsLookup(NULL,"system.version",NULL), 
	 kdsLookup(NULL,"system.evolution",NULL),
	 kdsLookup(NULL,"system.release",NULL));

  printf("welcome message is \"%s\"\n",kdsLookup(NULL,"system.welcome",NULL));
  kdsUnregister(NULL,"system.welcome");

  printf("welcome message is now\"%s\"\n",kdsLookup(NULL,"system.welcome",NULL));
  

  leave();
}
