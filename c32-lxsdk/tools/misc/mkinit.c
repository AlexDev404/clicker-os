/******************** Clicker Kernel Making Tool  ***********************
 ** AutoInit writer                                                    **
 **--------------------------------------------------------------------**
 ** Makes the "autoinit.c" file out of a list of source files (the     **
 ** kernel sources).                                                   **
 **                                                                    **
 ** usage: mkinit <inputfile1> <inputfile2> ... <inputfilen>           **
 ***********************************************************************/


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>

int extract(char *file, char* start, char endchar, char *replace)
{
  
  FILE *src=NULL;
  char buf[16384];
  int lb;

  if (!(src=fopen(file,"r"))) {
    fprintf(stderr,"cannot open %s",file);
    return 0;
  }
    
  while (fgets(buf,16384,src)!=NULL) {
    if (!strncmp(start,buf,strlen(start)-1)) {
      while (fgets(buf,16384,src)!=NULL) {
	lb=strlen(buf);
	buf[lb-1]=0; lb--;
	if (buf[lb-1]=='\x0d') {
	  buf[lb-1]=0;
	  lb--;
	}
	if (lb>0 && (buf[lb-1]==endchar))
	  break;
	printf(replace,buf);
      }
    }
  }
  fclose(src);
  return 1;
}    
int main(int argc,char *argv[])
{
  int i;
  if (argc==1) {
    fprintf(stderr,"usage: %s <file1> <file2> .. <filen>\n",argv[0]);
    exit(-1);
  }
  printf("#include <sys/global.h>\n");
  for (i=1;i<argc;i++)
    extract(argv[i],"/**** modinit_h ****/",'{',"%s;\n");
  printf("kInitSlot modinitTab[]={\n");
  for (i=1;i<argc;i++)
    extract(argv[i],"/**** modinit ****",'/',"%s\n");
  printf("{NULL,-1,NULL,NULL}};\n");
  exit(0);
}
