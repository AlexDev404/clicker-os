/* last debug : pype - 16-06-00 : double line */
/*             pype - 9.2.1 : multi-file support in iEof */
#include <fcntl.h>
#include "input.h"
#include "global.h"
#include "externs.h"



//#define DEBUG
#ifdef DEBUG
#    define D(x) x
#else
#    define D(x)
#endif

#define STDIN 0   /* fichier en entree */
#define TRUE 1
#define FALSE 0

#define LEXSIZE 16384    /* taille bloc physique (4096) */
#define BUFSIZE (LEXSIZE*4)   /* taille du buffer...  */
#define END (&bufStart[BUFSIZE])  /* pointeur sur fin du buffer */



char bufStart[BUFSIZE+1];   /* buffeur d'entree (+1 pour lexTerm) */
char *lexStart=END; /* pointeur sur le debut du semaphore courant */
char *lexEnd=END;  /* pointeur sur la fin du lexeme courant */
char *pos=END;  /* position courante dans le buffer d'entree */
char *bufEnd=END; /* pointeur sur la fin logique du buffeur */
int lastBloc=FALSE;  /* TRUE quand il n'y aura plus rien a lire sur le disque */


char toSave;   /* premier caractere du lexeme suivant*/
               /* utilise par lexTerm & lexUnTerm */
int inFile=STDIN;   /* fichier d'entree par defaut... */

int lineNo=1;
int incrementLineNo=0;

/* ---------- ROUTINE DE L'API ------------ */

/* ouvre un nouveau fichier en entree */
/* renvoit -1 en cas de probleme et le nouveau descripteur en cas de succes */
/* si l'ancien fichier n'etait pas l'entree standard, celui-ci sera ferme */
/* remarque: on initialise les pointeurs sur la fin du buffeur & on */
/* ne lit rien du disque.... */
int iOpen(char *fName)
{
  int desc;
  
  enter(DBLEX|DBMISC,"inp::iOpen");
  if ((desc=open(fName,O_RDONLY))!=-1) {
    sign("opened\n");
    if (inFile!=STDIN) close(inFile);
    inFile=desc;
    lexStart=lexEnd=pos=bufEnd=END;
    lastBloc=FALSE;
    sign("ready\n");
  }
  leave();
  lineNo=1;
  return desc;
}

/* ---------------------------------------------------------------------- */
/* lit des donnees sur le disque....                                      */
/* on conserve le lexeme courant, et on le nombre maximum                 */
/* de bloc du disque. On ajustera ensuite les pointeurs...                */
/* dont le marqueur lastBloc                                              */
/* -1 est renvoye si on ne peut pas lire assez de caracteres (sinon       */
/* nbbytes lus)                                                           */
/* ne peut pas etre appele si on est deja a la fin du fichier             */
/* ---------------------------------------------------------------------- */
int iFlush() 
{
  int toCopy=bufEnd-lexStart;  /* nombre de caracteres a conserver */
  int toShift=lexStart-bufStart;  /* decala a effectuer */
  int toRead=((END-bufEnd+toShift)/LEXSIZE)*LEXSIZE; /* nb caracteres a lire */
  int i=0;


  if (toRead<LEXSIZE) return -1;  /* on ne peut pas lire assez de caracteres */

  enter(DBLEX|DBMISC,"inp::iFlush");  
  /* copie du lexeme courant au debut du buffer */
  sign("* copying\n");
  while (i<toCopy) bufStart[i++]=lexStart[i];
  
  /* ajustement des pointeurs */
  sign("* adjusting pointers\n");
  lexStart-=toShift;
  lexEnd-=toShift;
  pos-=toShift;

  sign("* reading disk\n");
  i=read(inFile,pos,toRead);  /* lecture donnes du dique */
  if (i!=toRead) lastBloc=TRUE;  /* dernier bloc lu  */
  
  bufEnd=pos+i;  /* nouvelle fin logique du bazard... */
  leave();
  return i;
}

/* renvoit caractere suivant.... */
/* si on est a la fin du buffer, iFlush est appele.... */
/* renvoit -1 si on est a la fin du fichier... */
int advance()
{
  enter(DBINP|DBLEX|DBMISC,"inp::advance");
  if (lastBloc==TRUE && pos>=bufEnd) {
    if (nextFile()) return intleave(advance());
    else return intleave(-1);  /* EOF */
  }
  /* si la taille fichier est un multiple de LEXSIZE-> il se pourrait que */
  /* l'on lise 0 bytes.... ce qui signifie que l'on est a la fin du fichier */
  if (pos>=bufEnd && iFlush()==0) {
    if (nextFile()) 
      return intleave(advance());
    else
      return intleave(-1);  /* EOF */
  }

  leave();
  if (*(unsigned char *)pos=='\n') {
    incrementLineNo++; 
    sign("next line (now %i)",lineNo);
  }
  return *(unsigned char *)pos++;
}

/* debut du lexeme devient position courante */
void moveStart()
{
  enter(DBINP|DBLEX|DBMISC,"inp::moveStart");
  lexStart=lexEnd=pos;
  leave();
}

/* fin du lexeme devient position courante... */
void moveEnd()
{
  enter(DBINP|DBLEX|DBMISC,"inp::moveEnd");
  lexEnd=pos;
  leave();
}

/* rempile n caracteres.... */
void pushBack(int n)
{
  enter(DBINP|DBLEX|DBMISC,"inp::pushBack");
  pos-=n;
  leave();
}

void lexTerm()
{
  enter(DBINP|DBLEX|DBMISC,"inp::lexTerm");
  toSave=*lexEnd;
  *lexEnd='\0';
  leave();
}

void lexUnTerm()
{
  enter(DBINP|DBLEX|DBMISC,"inp::lexUnterm");
  *lexEnd=toSave;
  leave();
}

int iEof()
{
  enter (DBINP|DBLEX|DBMISC,"inp::iEof");
  if(lastBloc==TRUE && pos>=bufEnd)
	return intleave(!nextFile());
  else
	return intleave(FALSE);
}

int nextFile()
{
  if (toCompile->next) {
    toCompile=toCompile->next;
    iOpen(toCompile->filename);
#ifdef __VERBOSE__
    fprintf(stderr,"now processing %s\n",toCompile->filename);
#endif
    declareFile(toCompile->filename);
    lineNo=1; incrementLineNo=0;
    return 1;
  }
  return 0;
}
