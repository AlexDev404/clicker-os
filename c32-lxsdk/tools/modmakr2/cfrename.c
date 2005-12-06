#ifdef __USING_COFF__
#include <stdlib.h>
#include "global.h"
#include "coff.h"
#include "modmaker.h"
#define readError() error("error reading input file")
CFhead coffhead;
/*AOUTHDR aouthead;*/

char *inname[]={".data",".text",NULL};
char *outname[]={".link",".strs",NULL};


FILE *coff_open(char *name){
  FILE *f;

  enter(DBSUB,"open file");
  f=fopen(name,"r+b");
  if (!f) error ("cannot open input file");     // woops. no input file
  if (fread(&coffhead,sizeof(CFhead),1,f)!=1)
    readError();
  sign("comparing magic field %x to %x ",coffhead.f_magic,I386MAGIC);
  if (coffhead.f_magic!=I386MAGIC)
    error("bad file format (I386 required)");
  fseek(f,coffhead.f_opthdr,SEEK_CUR);
  /*
    if (fread(&aouthead,sizeof(AOUTHDR),1,f)!=1)
    readError();
    if (aouthead.magic!=ZMAGIC)
    error("bad format in optionnal header\n");
  */
  leave();
  return f;
}

//! generates a summary of a given COFF file
/*! the summary generation includes:
 *  - retrieves the ENTRY POINT (modLinkInfos)
 *  - loads each section in memory
 *  - checks the flags (the input file must be executable and have relocations)
 *  - loads (and create) the symbol table
 *  - find the symbols _reset and _init (if they exist) and store their address
 */
FILE *coff_rename(FILE *f)
{
  ushort nbs;          // how much SECTIONS do we have (?)
  ulong symp,symn;     // where are symbols and how many are they ?
  summary *sum;
  struct external_scnhdr sect;
  int i;

  enter(DBSUB,"renaming file");

  sign("------ ANALYSING HEADER --------\n");
  nbs=coffhead.f_nscns;
  sign("%i sections\n",nbs);  
  
  sign("--- INSPECTING SECTIONS HEADERS ---\n");
  for (i=0;i<nbs;i++) {
    int j;
    sign("section %i :\n",i);
    if(fread(&sect,SCNHSZ,1,f)!=1)
      readError();
    sign("name = %s, flags=%x ",sect.s_name,sect.s_flags);
    for (j=0;inname[j];j++) {
      //      sign("testing %s...",inname[j]);
      if (!strcmp(sect.s_name,inname[j])) {
	long here=ftell(f);
	sign("renaming to %s\n",outname[j]);
	strcpy(sect.s_name,outname[j]);
	sign("name = %s, flags=%x\n",sect.s_name,sect.s_flags);
	fseek(f,(long)-SCNHSZ,SEEK_CUR);
	if (fwrite(&sect,SCNHSZ,1,f)!=1) fatal("write error");
	fseek(f,here,SEEK_SET);
//	anykey();

	break;
      }
    }
  }
  sign("done\n");
  
  leave();
  return f;
}  


//--------------------------------------------------------------------
// Main routine
// usage: mkcoff <input file> <output file> <initial position>
//--------------------------------------------------------------------
main(int argc, char *argv[])
{
  DbLvl=10; DbMsk=0; stdebug=stderr;
  enter(DBMAIN,"main");
  if (argc>1) {
    fclose(coff_rename(coff_open(argv[1])));
  } else {
    fprintf(stderr,"usage : %s <coff file>\n",argv[0]);
  }
  leave();
  exit(0);
}
#else
#include <stdio.h>
#include <stdlib.h>
main(int argc, char *argv[])
{
  fprintf(stderr,"no renaming feature is necessary for this ABI\n");
  exit(-1);
}

#endif
