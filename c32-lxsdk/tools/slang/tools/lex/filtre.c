#include <stdio.h>
#include <sys/types.h>

#define PATERN1 "static yyconst short yy_nxt"
#define PATERN2 "static yyconst short int"

/* --------------------------------------------------------- */
/* traite le fichier genere par lex. extrait la definition de*/
/* l'automate et la sort sur la sortie standard              */
/* --------------------------------------------------------- */
int main(int argc,char *argv[]) {
  FILE *src=stdin;
  char *buf=(char *)malloc(16384);

  int i,ligne=0;

  if (argc==2) {
    if ((src=fopen(argv[1],"r"))==NULL) exit(-1);
  }

  
  while (fgets(buf,16384,src)!=NULL) {
    ligne++;
    if (!strncmp(PATERN1,buf,sizeof(PATERN1)-1)) {
      printf("short yy_nxt[][128] =\n");
      
       while (fgets(buf,16384,src)!=NULL) {
	 printf("%s",buf);
	 if (strlen(buf)>1 && (buf[strlen(buf)-2]==';')) break;
       }
    }
    if (!strncmp(PATERN2,buf,sizeof(PATERN2)-1)) {
      printf("int yy_accept[] =\n");
      while (fgets(buf,16384,src)!=NULL) {
	printf("%s",buf);
	if (strlen(buf)>1 && (buf[strlen(buf)-2]==';')) break;
      }
    }
    
  }
  
}


