#include <stdio.h>
#include <sys/types.h>


/* grand test de commentaire.
   Haha * je suis vicelard ;)
   n'est-ce / pas ? * * *
**    /
 */


void patchstring(char *src)
{
  static int indef=0;
  for (;*src;src++) {
    if (*src == '{') {
      if (!strncmp(src,"{/**/",5)) {
	memcpy(src,"def  ",5);
	indef++;
      }
      else *src=' ';
      
      break;
    }
    if (*src == '}') {
      if (!strncmp(src,"}/**/",5)) {
	memcpy(src,"fed  ",5);
	indef--;
      }
      else *src=' ';
      break;
    }
    if (indef && *src==';') *src=',';
  }
}

// petit test de commentaire sur une ligne.

int main(int argc,char *argv[]) 
{
  FILE *src=stdin;
  static char buf[16384];
  int i;
  
  if (argc==2) {
    if ((src=fopen(argv[1],"r"))==NULL) exit(-1);
  }
  
  while (fgets(buf,16384,src)) {
    patchstring(buf);
    printf("%s",buf);
  }
  
}
  

