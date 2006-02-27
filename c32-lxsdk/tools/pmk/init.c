/*********************************************************************
 ** Initialise the program and sets arguments up                    **
 **-----------------------------------------------------------------**
 **-----------------------------------------------------------------**
 ** Initial Release : pype - 16-02-01 - (from GuIdl)                **
 ** Last Change :     pype - 8.1.2 - converting to PROGMAKER.       **
 ********************************************************************/

#include "global.h"

extern clpSet clpLocal;
extern clpSet clpDebug;

//--------------------------------------------------------------------
// VARIABLES GLOBALES
struct appParams App={
  options:&clpLocal,
  outName:"noname.prg",
  entry: "_start",
  work: 1024,
  access : 4096,
  errors:0,
  linked:0,
  base: 16*1024*1024,
     nworkers:0,
};
/*int input=0;               // fichier principaux pour les E/S.
  FILE *output=NULL;
  char *infilename=NULL;
  char *outfilename="module.kmd";     // noms des fichiers E/S
*/

// crèe le fichier de sortie avec le nom demandé.
CLPFILTER(setOutput) {
  CHK_ARG(1,"setting output file");
  App.outName=GET_ARG(1);
  App.outFile=fopen(App.outName,"wb");
  if (!App.outFile) error("cannot create output file!");
  CLN_ARG(2);
}

// passe le fichier d'entrée au module input.
CLPFILTER(setInput) {
  CHK_ARG(1,"setting input file");
  App.inName=GET_ARG(1);
  CLN_ARG(2);
}

CLPFILTER(setLinked) {
  App.linked=1;
  CLN_ARG(1);
}

// options locales
clpSet clpFiles={
  "",5,"standard options",{
    {"-o",setOutput,"set output file name (default is noname.prg)"},
    {"--output",setOutput,"same as -o"},
    {"-i",setInput,"set input file name (must be provided)"},
    {"--input",setInput,"same as -i"},
    {"--linked",setLinked,"input is a linked .coff (vs gcc/asm produced)"},
  },
  &clpDebug
};

CLPFILTER(setWork) {
  CHK_ARG(1,"setting program work space");
  App.work=atoi(GET_ARG(1));
  CLN_ARG(2);
}
    
CLPFILTER(setAccess) {
  CHK_ARG(1,"setting accessible space");
  App.work=atoi(GET_ARG(1));
  CLN_ARG(2);
}
    

CLPFILTER(setEntry) {
  CHK_ARG(1,"setting program entry point");
  App.entry=GET_ARG(1);
  CLN_ARG(2);
}

CLPFILTER(setBgworker) 
{
   CHK_ARG(1,"setting worker thread entry point");
   if (App.nworkers>=MAX_WORKERS)
     error("too many background thread defined");
   App.worker[App.nworkers]=GET_ARG(1);
   App.nworkers++;

   CLN_ARG(2);
}



// options locales
clpSet clpLocal={
  "",7,"programming model options",{
       {
	  "--bgthread",setBgworker,"function name where an additionnal (background) thread should be started"
       }
     ,
       {"--work",setWork,"size of the program's workspace in pages (default is 4M)"},
    {"--access",setAccess,"size of the program's readable space (default is 16M)"},
    {"--entry",setEntry,"symbol to be used as entry point (default is _start)"},
    {"-w",setWork,"same as --work"},
    {"-a",setAccess,"same as --access"},
    {"-e",setEntry,"same as --entry"},
  },
  &clpFiles
};

// initialisation du brol
void init() 
{
  enter(DBMAIN,"init");
  if(!App.inName)
    error ("no input files");
  if(App.outFile) {
    sign("output file seems to be ready.\n");
  } else {
    sign("creating default output file ...\n");
    App.outFile=fopen(App.outName,"wb");
    if(!App.outFile) error("cannot create output file\a!\n");
  }
  sign("initializing modules ...\n ");
  leave();
}

