#include <stdio.h>
#include <signal.h>
#undef NULL
#include "clicker.h"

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

#include "kdsPolicy.c"

main(int argc,char *argv[])
{
 
  int i,dl,nbitems=0;
  
  dbInit();
  clickerInit();
  enter(DBMAIN,"main");

  kdsInit();
  kdsSvcInit();
  for (i=0;*(symbols[i].name);i++) {
    sign("registering %s",symbols[i].name);
    kdsRegister(NULL,symbols[i].name,symbols[i].flag,symbols[i].value);
  }
  sign("all registrations performed\n");
  anykey();

  kdsUpdate(NULL,"system.name",(kdsValue){str:"Clicker32 microKernel"});
  
  kdsRegister(NULL,"system.welcome",KDS_ATOMIC|KDSA_ALPHA,
	      (kdsValue){str:"Enj0y our dimensi0n"});

  anykey();
  dbknInit();
  anykey();
  dbKdsNaming(NULL);
  anykey();

  printf("Welcome to %s version %i.%i.%i\n",
	 kdsLookup(NULL,"system.name",NULL),
	 kdsLookup(NULL,"system.version",NULL), 
	 kdsLookup(NULL,"system.evolution",NULL),
	 kdsLookup(NULL,"system.release",NULL));
  printf("%s\n",kdsLookup(NULL,"system.welcome",NULL));

  modInit();
  modLoad("module.kmd");

  leave();
}

