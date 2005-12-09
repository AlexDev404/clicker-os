/* last change: pype 16-06-00 : spaces, tabs and carriage returns */

#include <stdio.h>
#include <stdlib.h>

#define MAXLENGTH 512

char *data;
int lineNr=1;

/* avance dans la chaine jusqu'a ce que l'on trouve */
/* le caractere brk. si on arrive a la fin de la chaine  */
/* alors on arrete tout.... (code de retour 2) */
char *adv(char *str,char brk)
{
  while (*str!=brk) {
    if (*str=='\0') {
      printf("erreur a la ligne %i \n",lineNr);
      exit(2);
    }
    str++;
  }
  return str;
}

void process(FILE *src,FILE *lex,FILE *hash)
{
  char *cStart,*mStart,*lStart;
  int symNr=1;
  int toOutput;

  fprintf(lex,"%%%\n");  /* affiche %% */

  while (fgets(data,MAXLENGTH,src)!=NULL) {
    //printf("%s",data);
    if (strlen(data)>1 && data[0]!='#') {
    
      /* se cadre sur le debut du code de retour */
      cStart=adv(adv(adv(data,'\'')+1,'\'')+1,'(')+1;
      *(mStart=adv(cStart,')'))='\0';
      
      while (*++mStart==' ');
      *(lStart=adv(mStart,' '))='\0';
      while (*++lStart==' ');

      toOutput=1;

      /* effectue sortie dans le fichier h */
      if (strcmp(mStart,"DEFAULT")==0) {
	fprintf(hash,"case %i: ",symNr);
	fprintf(hash,"return(intleave(GS_%s));\n",cStart);
      } else if (strcmp(mStart,"SKIP")==0) {
	toOutput=0;
	//fprintf(hash,"break;\n");
      } else {
	fprintf(hash,"case %i: ",symNr);
	fprintf(hash,"%s; break;\n",mStart);
      }

      if (toOutput) {
	fprintf(lex,"%s",lStart);
	// printf("[%s] [%s] %s",cStart,mStart,lStart);
	symNr++;
      }
    }
    lineNr++;
  }
  /* PYPE ADDS -> */
  fprintf(hash,"case %i: break;",symNr);
  fprintf(lex,"[ \\t\\n\\015]+");
  symNr++;
  /* <- PYPE ENDS */
  fprintf(lex,"\n");
}

int main(int argc,char *argv[])
{
  FILE *src,*lex,*hash;
  data=(char *)malloc(MAXLENGTH);

  if (argc>1) {
    if ((src=fopen(argv[1],"r"))==NULL) {
      printf("erreur lors de l'ouverture du fichier %s \n",argv[1]);
      exit(1);
    }
    if ((lex=fopen("../in/lex.lex","w"))==NULL) {
      printf("erreur creation fichier in/lex.lex\n");
      exit(1);
    }
    if ((hash=fopen("../out/todo.h","w"))==NULL) {
      printf("erreur creation fichier out/todo.h\n");
      exit(1);
    }
    process(src,lex,hash);
  } else {
    printf("%s auxfile lexfile\n",argv[0]);
    exit(2);
  }
      
    
 
  return 0;
}
