/******************** Clicker Kernel Making Tool  ***********************
 ** Slang filter                                                       **
 **--------------------------------------------------------------------**
 ** This will inspect a list of c files and filter them by keeping only**
 ** those having a -- slang -- comment on their first line             **
 **                                                                    **
 ** usage: mkinit <inputfile1> <inputfile2> ... <inputfilen>           **
 **--------------------------------------------------------------------**
 ** last change: forces "services.c" to be the last input file ;)      **
 ***********************************************************************/


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

int check(char *file, char* start)
{
  FILE *src=NULL;
  char buf[16384];
  int lb;
  int ret=0;

  //  fprintf(stderr,"[%s]",file);
  if (!(src=fopen(file,"r"))) {
    fprintf(stderr,"cannot open %s",file);
    return 0;
  }
    
  if (fgets(buf,16384,src))
    if (strncmp(buf,start,strlen(start))==0)
      ret=1;
  fclose(src);
  return ret;
}    


int main(int argc,char *argv[])
{
  int i;
  if (argc==1) {
    fprintf(stderr,"usage: %s <file1> <file2> .. <filen>\n",argv[0]);
    exit(-1);
  }
  for (i=1;i<argc;i++)
    if (!strcmp(argv[i],"kernel/services.c"))
      printf("%s\n",argv[i]);
#ifdef __VERBOSE__
    else fprintf(stderr,"[%s]\n",argv[i]);
#endif
  for (i=1;i<argc;i++)
    if (strcmp(argv[i],"kernel/services.c") && 
	check(argv[i],"/* -- slang -- */"))
      printf("%s\n",argv[i]);
  exit(0);
}
