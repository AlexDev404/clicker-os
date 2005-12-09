/************************************
 ** Version Filter
 **----------------------------------
 ** makes version.h out of 3 numbers
 ** read on stdin and the name found 
 ** in the arguments.
 ************************************/
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

int main(int argc, char *argv[])
{
  char buffer[256];
  int v,e,r;
  
  printf("/* auto-generated file, do not edit */\n\n");

  fgets(buffer,256,stdin);
  v=atoi(buffer);

  fgets(buffer,256,stdin);
  e=atoi(buffer);

  fgets(buffer,256,stdin);
  r=atoi(buffer);

  printf("#define SYSTEM_NAMESTRING \"%s\"\n",argv[1]);
  printf("#define SYSTEM_VERSION %i\n",v);
  printf("#define SYSTEM_EVOLUTION %i\n",e);
  printf("#define SYSTEM_RELEASE %i\n",r);
  exit(0);
};
