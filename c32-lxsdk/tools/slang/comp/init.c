/*********************************************************************
 ** PPP Team Compiler Kit                                           **
 **-----------------------------------------------------------------**
 ** compilateur bas‚ sur une table SR                               **
 **-----------------------------------------------------------------**
 ** Initial Release : pype - 27-05-00                               **
 ** Last Change :     nope                                          **
 ********************************************************************/

#include "global.h"
#include <signal.h>


//--------------------------------------------------------------------
// VARIABLES GLOBALES pour le compilateur
int input=0;               // fichier principaux pour les E/S.
int module=0;
FILE *output=NULL;
FILE *echo=NULL;
char *infilename=NULL;
char *outfilename="out.c";     // noms des fichiers E/S


CLPFILTER(moduleMode) {
  module=1;
  CLN_ARG(1);
}

CLPFILTER(innerTest) {
  int i;
  printf("Syntax classes:\n");
  for (i=0;i<NBCLASS;i++)
    printf("%i: \t%s\n",i,TokenName[i]);
  printf("\nSyntax symbols:\n");
  for (;i<NBTOKENS;i++)
    printf("%i: \t%s\n",i,TokenName[i]);
  exit(0);
}

CLPFILTER(setEcho) {
  CHK_ARG(1,"setting output file");
  outfilename=GET_ARG(1);
  echo=fopen(outfilename,"w");
  if (!echo) fprintf(stderr,"cannot create echo file!");
  CLN_ARG(2);
}

// crŠe le fichier de sortie avec le nom demand‚.
CLPFILTER(setOutput) {
  CHK_ARG(1,"setting output file");
  outfilename=GET_ARG(1);
  output=fopen(outfilename,"w");
  if (!output) error("cannot create output file!");
  CLN_ARG(2);
}

// passe le fichier d'entr‚e au module input.
CLPFILTER(setInput) {
  fileslist *temp;
  CHK_ARG(1,"setting input file");
  infilename=GET_ARG(1);
  
  temp=(fileslist *)palloc(sizeof(fileslist),1);
  temp->filename=infilename;
  temp->next=toCompile;
  toCompile=temp;

  //  input=iOpen(infilename);
  if (input==-1) error("cannot open input file!");
  CLN_ARG(2);
}

// options locales
clpSet clpLocal={
  "",7,"standard options",{
    {"-o",setOutput,"set output file name (default is out.c)"},
    {"--output",setOutput,"same as -o"},
    {"-i",setInput,"set input file name (must be provided)"},
    {"--input",setInput,"same as -i"},
    {"-e",setEcho,"set an echo file (for debug, default is none)"},
    {"-m",moduleMode,"output file describes a module (rather than kernel)"},
    {"--check",innerTest,"produces a grammar summary (debug)"},
  },
  NULL
};

static void segfaultHandler(int i)
{
    fprintf(stderr,"INTERCEPTED SIGSEGV(%x)\n",i);
    fatal(NULL);
}

// initialisation du brol
void init()
{
  ushort i,j;
  int fdesc;
  enter(DBMAIN,"init");
  if(output) {
    sign("output file seems to be ready.\n");
  } else {
    sign("creating default output file ...\n");
    output=fopen("out.c","w");
    if(!output) error("cannot create output file\a!\n");
  }
  if(!toCompile) {
    fprintf(stderr,"no input files");
    exit(0);
  }

  sign("compiling \"%s\"",toCompile->filename);
  fdesc=iOpen(toCompile->filename);
  if (!fdesc) error("cannot find input file!");
  sign("initializing modules ...\n ");
  ttInit(output);
  ctxInit();
  tnkInit();
  /*  sign("checking SrTable...");
      for (i=0;i<NBTOKENS;i++)
      for (j=NBCLASS;j<NBTOKENS;j++)
      srTable(i,j);
  */
  signal(SIGSEGV,segfaultHandler);


  leave();
}


int IS_LITTERAL(ushort tk)
{
  int idx;
  int pos;
  enter(DBMISC,"IS_LITTERAL");
  sign("token: %s\n",TokenName[tk]);
  if (tk>=NBCLASS) tk-=NBCLASS;
  idx=tk/32;
  sign("looking into hint[%i] (=%x)\n",idx,litteralHint[idx]);
  pos=tk%32;
  sign("checking position %i\n",pos);
  sign("this is%b a litteral\n",
       (litteralHint[idx] & (1<<pos)),""," not");
  leave();
  return litteralHint[idx] & (1<<pos);
}



int IS_NAME(ushort tk)
{
  int idx;
  int pos;
  enter(DBMISC,"IS_NAME");
  sign("token (%i): %s\n",tk,TokenName[tk]);
  if (tk>=NBCLASS) tk-=NBCLASS;
  idx=tk/32;
  sign("looking into hint[%i] (=%x)\n",idx,nameHint[idx]);
  pos=tk%32;
  sign("checking position %i\n",pos);
  sign("this is%b a name\n",
       (nameHint[idx] & (1<<pos)),""," not");
  leave();
  return nameHint[idx] & (1<<pos);
}

