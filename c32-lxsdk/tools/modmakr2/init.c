/*********************************************************************
 ** Initialise the program and sets arguments up                    **
 **-----------------------------------------------------------------**
 **-----------------------------------------------------------------**
 ** Initial Release : pype - 16-02-01 - (from GuIdl)                **
 ** Last Change :     nope                                          **
 ** Last Debug : pype - 8.1.2 : binary open for default output file **
 ********************************************************************/

#include "global.h"
#include "modmaker.h"

extern clpSet clpLocal;
extern clpSet clpDebug;



//--------------------------------------------------------------------
// VARIABLES GLOBALES
struct appParams App={
  options:&clpLocal,
  outName:"module.kmd",
  target:0x400000,
  type:MOD_ENDLEVEL,
  name:"NONAME",
  autoImported:0,
  errors:0,
  xheaders_cnt:0,
};
/*int input=0;               // fichier principaux pour les E/S.
  FILE *output=NULL;
  char *infilename=NULL;
  char *outfilename="module.kmd";     // noms des fichiers E/S
*/

// cr,Ah(Be le fichier de sortie avec le nom demand,Ai(B.
CLPFILTER(setOutput) {
  CHK_ARG(1,"setting output file");
  App.outName=GET_ARG(1);
  App.outFile=fopen(App.outName,"wb");
  if (!App.outFile) error("cannot create output file!");
  CLN_ARG(2);
}

// passe le fichier d'entr,Ai(Be au module input.
CLPFILTER(setInput) {
  CHK_ARG(1,"setting input file");
  App.inName=GET_ARG(1);
  CLN_ARG(2);
}

// options locales
clpSet clpFiles={
  "",4,"standard options",{
    {"-o",setOutput,"set output file name (default is out.c)"},
    {"--output",setOutput,"same as -o"},
    {"-i",setInput,"set input file name (must be provided)"},
    {"--input",setInput,"same as -i"},
  },
  &clpDebug
};

// d,Ai(Bfinir l'adresse de relogement.
CLPFILTER(setStart) {
  CHK_ARG(1,"setting relocation start");
  App.target=strtoul(GET_ARG(1),NULL,0);
  CLN_ARG(2);
}

CLPFILTER(setType) {
  char *type;
  CHK_ARG(1,"setting module type");
  type=GET_ARG(1);
  if (!strcmp(type,"kernal")) App.type=MOD_KERNAL;
  else if(!strcmp(type,"system")) App.type=MOD_SYSTEM;
  else if(!strcmp(type,"intermediate")) App.type=MOD_INTERMEDIATE;
  else if(!strcmp(type,"endlevel")) App.type=MOD_ENDLEVEL;
  else error("invalid module type");
  CLN_ARG(2);
}

CLPFILTER(setTypeK) {
  App.type=MOD_KERNAL;
  CLN_ARG(1);
}

CLPFILTER(setTypeS) {
  App.type=MOD_SYSTEM;
  CLN_ARG(1);
}

CLPFILTER(setTypeI) {
  App.type=MOD_INTERMEDIATE;
  CLN_ARG(1);
}

CLPFILTER(setTypeE) {
  App.type=MOD_ENDLEVEL;
  CLN_ARG(1);
}

CLPFILTER(setName) {
  CHK_ARG(1,"setting module name");
  App.name=GET_ARG(1);
  CLN_ARG(2);
}

CLPFILTER(setAuto) {
  App.autoImported=1;
  CLN_ARG(1);
}

CLPFILTER(setDos) {
  App.dosSymbols=1;
  CLN_ARG(1);
}

CLPFILTER(setXheader) {
  CHK_ARG(2,"setting extra header");
  App.xheaders[App.xheaders_cnt].tag=GET_ARG(1);
  if (strlen(App.xheaders[App.xheaders_cnt].tag)!=4)
    error("extra headers tagz MUST be 4 characters long");
  App.xheaders[App.xheaders_cnt].file=GET_ARG(2);
  App.xheaders[App.xheaders_cnt].mandatory=0;
  App.xheaders_cnt++;
  if (App.xheaders_cnt>MAX_XHEADERS) error("too many additionnal headers");
  CLN_ARG(3);
}

CLPFILTER(setMXheader) {
  CHK_ARG(2,"setting extra mandatory header");
  App.xheaders[App.xheaders_cnt].tag=GET_ARG(1);
  if (strlen(App.xheaders[App.xheaders_cnt].tag)!=4)
    error("extra headers tagz MUST be 4 characters long");
  App.xheaders[App.xheaders_cnt].file=GET_ARG(2);
  App.xheaders[App.xheaders_cnt].mandatory=1;
  App.xheaders_cnt++;
  if (App.xheaders_cnt>MAX_XHEADERS) error("too many additionnal headers");
  CLN_ARG(3);
}

CLPFILTER(setIXheader) {
  CHK_ARG(2,"setting extra header");
  App.xheaders[App.xheaders_cnt].tag=GET_ARG(1);
  if (strlen(App.xheaders[App.xheaders_cnt].tag)!=4)
    error("extra headers tagz MUST be 4 characters long");
  App.xheaders[App.xheaders_cnt].file=GET_ARG(2);
  App.xheaders[App.xheaders_cnt].mandatory=2;
  App.xheaders_cnt++;
  if (App.xheaders_cnt>MAX_XHEADERS) error("too many additionnal headers");
  CLN_ARG(3);
}

CLPFILTER(setMIXheader) {
  CHK_ARG(2,"setting extra mandatory header");
  App.xheaders[App.xheaders_cnt].tag=GET_ARG(1);
  if (strlen(App.xheaders[App.xheaders_cnt].tag)!=4)
    error("extra headers tagz MUST be 4 characters long");
  App.xheaders[App.xheaders_cnt].file=GET_ARG(2);
  App.xheaders[App.xheaders_cnt].mandatory=3;
  App.xheaders_cnt++;
  if (App.xheaders_cnt>MAX_XHEADERS) error("too many additionnal headers");
  CLN_ARG(3);
}



clpSet clpExperimental={
  "--x",6,"experimental options & extra features",{
    {"-dos",setDos,"symbols have leading underscore (useless if auto=off)"},
    {"-auto",setAuto,"turn on automatic namespace importation"},
    {"-hdr",setXheader,"adds an extra header to the module\n"
     "\tusage: --x-hdr <4bytes tag> <filename>"},
    {"-mhdr",setMXheader,"adds an extra header that the kernel will have\n"
     "\tto support. Usage: see --x-hdr."},
    {"-ihdr",setIXheader,"adds an extra header (inlined).\n"
     "\tusage: --x-ihdr <4bytes tag> <data>"},
    {"-mihdr",setMIXheader,"adds an extra mandatory inlined header."},
  },
  &clpFiles

};
    
// options locales
clpSet clpLocal={
  "",8,"target options",{
    {"--target",setStart,"sets the default target address"},
    {"--mode",setType,"sets the module type. Valid arguments are "
     "'kernal', 'system', 'intermediate' or 'endlevel'"
    },
    {"--name",setName,"sets the module name."},
    {"-t",setStart,"same as --target (default value is 0x400000)"},
    {"-mk",setTypeK,"same as --mode kernal"},
    {"-ms",setTypeS,"same as --mode system"},
    {"-mi",setTypeI,"same as --mode intermediate"},
    {"-me",setTypeE,"same as --mode endlevel"},
  },
  &clpExperimental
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

