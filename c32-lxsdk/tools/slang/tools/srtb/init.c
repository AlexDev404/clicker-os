#include "global.h"
#include "srtbuild.h"
#include "textfile.h"

#define NAMELENGHT 256
// interface CLP
char sroutname[NAMELENGHT];
char humanoutname[NAMELENGHT];
#define SROUTEXT ".sr"
#define HUMANOUTEXT ".html"

// etat de l'application:
typedef enum appStatus {
  NORUN=0,         // impossible de lancer le programme
  INPUT=1,         // fichier d'entrée spécifié
  OUTPUT=2,        // fichier de sortie spécifié
  OK=3,            // programme pret.
  HUMAN=4          // générer un fichier "lisible"  
} appStatus;
appStatus appStat=NORUN;

// Ouvrir le fichier d'entree (de grammaire) et placer son
// descripteur dans grammar.
CLPFILTER(clpInputFile)
{
  FILE *Gfile;
  
  CHK_ARG(1,"grammar file (-g)");
  fprintf(stderr,"opening grammar file");
  inputname=GET_ARG(1);
  Gfile=tkOpen(inputname,".grm");
  if (!Gfile) fatal("Opening Grammar File");
  appStat|=INPUT;
  grammar=Gfile;
  CLN_ARG(2);
}

CLPFILTER(clpOutputFile)
{
  CHK_ARG(1,"output file");
  outputname=GET_ARG(1);
  CLN_ARG(2);
}
  
CLPFILTER(clpHumanFile)
{
  appStat|=HUMAN;
  CLN_ARG(1);
}

clpSet clpLocal={
  "-",3,"SR table Builder Options",{
   {"g",clpInputFile,"Specify Grammar Filename"},
   {"o",clpOutputFile,"Specify SR output filename"},
   {"h",clpHumanFile,"Generate a human-readable HTML SR table"}}
  ,NULL
};

void init(void)
{
  int i,j;
  enter(DBSUB,"Initializing");

  if((appStat & INPUT)!=INPUT) 
    error("no input file provided!");

  // Ouverture des fichiers de sortie.
  sign("copy names...");
  MKFILENAME(sroutname,outputname,SROUTEXT);
  MKFILENAME(humanoutname,outputname,HUMANOUTEXT);

  initNames();

  sign("open files...");
  if(!(srout=fopen(sroutname,"w")))
    fatal("opening output file");

  // Initialisation des tables
  sign("Wiping Tables");
  SynClass[VOID]="<no class>";
  for (i=0;i<SYNCLASSMAX;i++) {
    SynClass[i]="<NO CLASS>";
    Rulez[i]=NULL;
  }
  for (i=0;i<TERMSYMMAX;i++) TermSym[i]="";
  TermSym[0]="#SBAR";
  
  for(i=0;i<SYNCLASSMAX+TERMSYMMAX;i++)
    for(j=0; j<SYNCLASSMAX+TERMSYMMAX;j++)
      SrTable[i][j]=NOPE;
  
  ShiftList=NULL;ReduceList=NULL;
  leave();
}
