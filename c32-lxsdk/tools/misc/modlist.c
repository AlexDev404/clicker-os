/******************** Clicker Kernel Making Tool  ***********************
 ** DiskImage writer                                                   **
 **--------------------------------------------------------------------**
 ** Makes a disk image out of a collection of file. The disk image just**
 ** regroup the datas of each file and puts a directory in the header. **
 **                                                                    **
 ** usage: image  <inputfiles> [-o <outputfile>]                       **
 **        default output file is "disk.img"                           **
 **--------------------------------------------------------------------**
 ** Last Change: Pype 04.02.01 : remove the 64K constraint             **
 **                   05.03.01 : automatically recognize KMOD files    **
 ***********************************************************************/
#include <stdlib.h>
#include <string.h>
#include "global.h"

FILE *Output;
/*
  int getClass(char *name) 
  {
  if (strlen(name)>4 && !strncmp(name+strlen(name)-4,4,".kmd"))
  return WORD('K','M','O','D');
  else return WORD('F','I','L','E');
  }
*/

char *getBaseName(char *name)
{
  char *c=name+strlen(name)-1;

  enter(DBSUB,"getBaseName");
  while (*c!='.' && *c!='/' && (int)c>(int)name)
    c--;
  sign("%s",c);
  if (c==name) {leave(); return name;}
  if (*c=='/') {leave(); return c+1; }
  *c=0;
  sign("--CUT--\n");
  c--;
  while (*c!='/' && (int)c>(int)name)
    c--;
  sign("%s",c);
  if (c==name) {leave(); return name;}
  else {leave(); return c+1;}
}

int clpSetOutput(clpArg arg,int from)
{
  clpCheck(arg,from,1,"-o");
  /*  fclose(Output); */
  Output=fopen(*(arg.v+from+1),"wb");
  if(!Output) fatal("opening output file");
  clpRemove(&arg,from,2);
  return arg.c-2;
}

clpSet clpCoffMaker={
  "-",1,"CoffMaker General Options",
  {{"o",&clpSetOutput,"define output file"}
  },NULL
};


char buffer[8];

int main(int argc, char *argv[])
{
  int i;
  clpArg arg={argc,argv};

  clpCoffMaker.next=clpOptions;
  clpOptions=&clpCoffMaker;
  Output=NULL;

  arg.c=clpProcess(clpOptions,arg);
  if(!Output) {
	sign("using default output file \"disk.img\"");
	Output=fopen("modlist","wb");
	anykey();
  }

  enter(DBMAIN,"main");
  sign("reading files...\n");
  for (i=1;i<arg.c;i++) {
    sign(".");
    memset(buffer,0,8);
    strncpy(buffer,getBaseName(argv[i]),8);
    if (fwrite(buffer,8,1,Output)!=1) error ("writing output file");
  }
     
  fclose(Output);
  leave();
  exit(0);
}
    
