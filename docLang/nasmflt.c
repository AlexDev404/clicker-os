#include <stdio.h>
#include <sys/types.h>


/* grand test de commentaire.
   Haha * je suis vicelard ;)
   n'est-ce / pas ? * * *
**    /
 */


void stringifier(char *src)
{
  static int instring=0;
  for (;*src;src++) {
    if (*src == '#') {
      *src='"';
      instring=!instring;
    }
    if (instring && *src=='\n') *src=0;
    if (instring && *src=='\t') *src=' ';
    if (instring && *src=='^') {
      *(src-1)='_';
      strcpy(src,src+2);
    }
  }
}

// petit test de commentaire sur une ligne.

int main(int argc,char *argv[]) {
  FILE *src=stdin;
  static char buf[16384];
  int i;

  if (argc==2) {
    if ((src=fopen(argv[1],"r"))==NULL) exit(-1);
  }

  while (fgets(buf,16384,src)) {
    // removes %lines or remaining %nasm-preprocessor commands
    if (buf[0]!='%' && strlen(buf)>1) {
      // replaces $ by ;
      if (buf[strlen(buf)-2]=='$') buf[strlen(buf)-2]=';';
      stringifier(buf);
      printf("%s",buf);
    }
    
  }
  
}
