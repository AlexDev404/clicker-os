#include <stdio.h>
#include <signal.h>
#undef NULL
#include "clicker.h"


main(int argc,char *argv[])
{
 
  int i,dl,nbitems=0;
  
  dbInit();
  clickerInit();
  enter(DBMAIN,"main");

  mmInit();

  pgInit();
  pgTest();

  leave();
}

