/********************************************************************
 ** Input COFF file processing
 ** if you don't need entry point of A.OUT header, i suggest you just
 ** not define __AOUT__ and you'll be able to process COFF files just
 ** as they're going out of compiler (not linked)
 **------------------------------------------------------------------
 ** Last change: pype@21.02.01 : _init & _reset symbols support
 ** pype@10.1.2: optionnal header really optionnal.
 ** pype@8.3.1 : detecting unresolved (misspelled) symbols.
 *********************************************************************/

#include <string.h>
#include "global.h"
#include "coff2sfs.h"
#include "summary.h"

#define readError() error("error reading input file")
CFhead coffhead;
AOUTHDR aouthead;

//! Opens the coff file
/*! This will open the file *name, reads the headers and checks
 *  the magic fields
 */ 
FILE *coff_open(char *name){
  FILE *f;

  enter(DBSUB,"open file");
  f=fopen(name,"rb");
  if (!f) error ("cannot open input file");     // woops. no input file
  if (fread(&coffhead,sizeof(CFhead),1,f)!=1)
    readError();
  sign("comparing magic field %x to %x ",coffhead.f_magic,I386MAGIC);
  if (coffhead.f_magic!=I386MAGIC)
    error("bad file format (I386 required)");
#ifdef __USE_AOUT__
  if (fread(&aouthead,sizeof(AOUTHDR),1,f)!=1)
    readError();
  sign("comparing aout headers %x to %x",aouthead.magic,ZMAGIC);
  if (aouthead.magic!=ZMAGIC)
    error("bad format in optionnal header\n");
#endif
  leave();
  return f;
}

//! returns the name of a COFF symbol
/*! note that all names longer than E_SYMNMLEN will be transformed
 *  into <name~1>.
 */
char csn_buf[32];

char *coff_symbolname(FILE* f,SYMENT *s)
{
  char *t;
  if (s->e.e.e_zeroes) {  /* inlined name */
    t=(char *)calloc(E_SYMNMLEN+1,1);
    strncpy(t,s->e.e_name,E_SYMNMLEN);
    t[E_SYMNMLEN]=0;
  } else {  /* remote name */
    long here=ftell(f);
    fseek(f,coffhead.f_symptr+(sizeof(struct external_syment)
	   *coffhead.f_nsyms)+s->e.e.e_offset,SEEK_SET);
    fread(csn_buf,1,32,f);
    csn_buf[31]=0;
    t=(char *)calloc(strlen(csn_buf)+1,1);
    strcpy(t,csn_buf);
    fseek(f,here,SEEK_SET);
  }
  return t;
}

//! extract the adress of a symbol
ulong coff_symbolvalue(summary *sum, int idx)
{
  if(idx>=0 && sum->symbols[idx].addr!=-1)
    return sum->symbols[idx].addr;
  else {
    fprintf(stderr,"error: relocation to a bad symbol %s",sum->symbols[idx].name);
  }
}

//! loads the symbol table.
SymTable* coff_loadsymbols(FILE *f,summary *sum, ulong base[], int nscn)
{
  SymTable *tgt;
  SYMENT temp;
  int i,j;
  ulong offset=sum->binhead->f_symptr;
  ulong nb=sum->binhead->f_nsyms;

  enter(DBFILE,"coff::loadSymbols");
  sign("allocating memory...\n");
  tgt=(SymTable *)calloc(sizeof(coffSymTable),nb);
  sign("moving to table...\n");
  fseek(f,offset,SEEK_SET);


  for (i=0;i<nb;i+=(temp.e_numaux+1)) {
    fread(&temp,sizeof(SYMENT),1,f);
    sign("%i : \t%x (%i:%x) class=%i\t",i,temp.e_value,
	 temp.e_scnum,base[temp.e_scnum-1],
	 temp.e_sclass);

    tgt[i].name=coff_symbolname(f,&temp);
    sign("\"%s\"\t",tgt[i].name);

    if (temp.e_scnum>0 && temp.e_scnum<=nscn) {
      switch(temp.e_sclass) {
      case C_AUTO:
      case C_REG:
      case C_MOS ... C_FIELD:
      case C_BLOCK ... C_EFCN:
	tgt[i].addr=INVALID_ADDR;
	sign("<TAGGED INVALID>");
	break;
      default:
	if (!(temp.e_sclass==C_STAT && temp.e_type!=T_NULL))
	  tgt[i].addr=base[temp.e_scnum-1]+
	    ((App.linked)?0:temp.e_value);
	else tgt[i].addr=temp.e_value; // section ;)
	//	tgt[i].scnno=temp.e_scnum-1
	sign("<%x>",tgt[i].addr);
	break;
      }
    }
    else if (temp.e_scnum==0 && strncmp(tgt[i].name,".file",5) &&
	     strncmp(tgt[i].name,".absolut",8)) {
	fprintf(stderr,"warning: unexpected extern symbol [%s] in section(%i)\n",
		tgt[i].name,temp.e_scnum);
	App.errors++;
    }
    sign("\taux = %i",temp.e_numaux);
    fseek(f,(long)temp.e_numaux*sizeof(SYMENT),SEEK_CUR);
    
    sign("\n");
  }
  leave();
  return tgt;
}


SectionInfo *coff_loadsection(FILE *f,SCNHDR *s, int no)
{
  SectionInfo *me=(SectionInfo*)calloc(sizeof(SectionInfo),1);
  void* data;
  long currPos;

  enter(DBFILE,"coff::loadSection");
  sign("keeping old position\n");
  currPos=ftell(f);
  sign("loading section %s...\n",s->s_name);
  sign("  load location is %x\n",s->s_paddr);
  me->scnno=no;
  me->base=s->s_paddr;
  sign("  size is %x\n",s->s_size);
  me->size=s->s_size;
  if (s->s_flags!=STYP_BSS) {
    sign("reading raw datas...\n");
    data=(void*)calloc(1,me->size);
    fseek(f,s->s_scnptr,SEEK_SET);
    fread(data,1,me->size,f);
  }
  else {
    sign("no datas in BSS section\n");
    data=NULL;
  }
  me->data=data;
  sign("keeping a copy of the whole information.\n");
    
  me->header=(SCNHDR*)calloc(SCNHSZ,1);
  memcpy(me->header,s,SCNHSZ);
  sign("moving back to sections\n");
  fseek(f,currPos,SEEK_SET);
  leave();
  return me;
}


//! generates a summary of a given COFF file
/*! the summary generation includes:
 *  - retrieves the ENTRY POINT (modLinkInfos)
 *  - loads each section in memory
 *  - checks the flags (the input file must be executable and have relocations)
 *  - loads (and create) the symbol table
 *  - find the symbols _reset and _init (if they exist) and store their address
 */
summary *coff_analyse(FILE *f)
{
  ushort nbs;          // how much SECTIONS do we have (?)
  ulong symp,symn;     // where are symbols and how many are they ?
  summary *sum;
  struct external_scnhdr sect;
  int i;

  enter(DBSUB,"analyse input coff file");

  sum=(summary*)calloc(sizeof(summary),1);
#ifdef __AOUT__
  sum->entry=aouthead.entry;
#else
  sum->entry=0;
#endif
  sum->init=INVALID_ADDR;
  sum->reset=INVALID_ADDR;

  sign("------ ANALYSING HEADER --------\n");
  nbs=coffhead.f_nscns;
  sum->nbSections=nbs;
  sum->sectionsBase=(ulong*)calloc(sizeof(ulong),nbs);

  sign("%i sections\n",nbs);  
#ifdef __SECTIONS_COUNT_CHECK__
  if (nbs<2) error("invalid number of sections");
#endif
  symp=coffhead.f_symptr;
  symn=coffhead.f_nsyms;
  if (symn) sign("%i symbols located @ %x\n",symn,symp);
  else error("no symbol table found");

  {
    ushort f=coffhead.f_flags;
    
    sign("analysing flags:\n");
    sign ("%s\n",(f & F_RELFLG)?"- Relocations stripped":
	  "+ Relocations present");
    sign("%s\n",(f & F_EXEC)?"+ executable":
	 "- not executable (unresolved references remains)") ;
    sign("%s\n",(f & F_LNNO)?"- Line numbers stripped":
	 "+ Line numbers present");
    sign("%s\n", (f & F_LSYMS)?"- Local symbols stripped\n":
	 "+ Local symbols present");
#ifdef __COFF_NEED_RELOCS__    
    if (f&F_RELFLG) error("Relocation needed!");
#endif
#ifdef __COFF_NEED_EXEC__
    if (!(f&F_EXEC)) error("File should be executable");
#endif
  }
  
  sign("--- INSPECTING SECTIONS HEADERS ---\n");
  for (i=0;i<nbs;i++) {
    sign("section %i :\n",i);
    if(fread(&sect,SCNHSZ,1,f)!=1)
      readError();
    sum->sectionsBase[i]=sect.s_paddr;
    sign("name = %s, flags=%x ",sect.s_name,sect.s_flags);
    if (!strcmp(sect.s_name,".data")) {
      sign("-- DATA SECTION FOUND\n");
      sum->data=coff_loadsection(f,&sect,i);
    }
    else if (!strcmp(sect.s_name,".text")) {
      sign("-- TEXT SECTION FOUND\n");
      sum->text=coff_loadsection(f,&sect,i);
    }
    else if (!strcmp(sect.s_name,".bss")) {
      sign("-- BSS SECTION FOUND\n");
      sum->bss=coff_loadsection(f,&sect,i);
    }
    else if (!strcmp(sect.s_name,".link")) {
      sign("-- LINK SECTION FOUND\n");
      sum->link=coff_loadsection(f,&sect,i);
    }
    else sign("-- SKIPPING UNKNOWN SECTION\n");
  }
#ifdef __IMPLICIT_SYMBOLS_LOADING__
  sum->symbols=coff_loadsymbols(f,symp,symn,sum->sectionsBase,sum->nbSections);
#endif 
  sum->nbsymbols=symn;
  sum->binhead=&coffhead;

  leave();
  return sum;
}



//! relocates a section
void coff_relocate(FILE* f,summary *sum,SectionInfo *s,ulong target) {
  int i;
  RELOC temp;
  ulong val;
  enter(DBSUB,"coff::relocate");
  sign("-----  RELOCATING SECTION IMAGE %x (%s) ----\n",s->data,s->header->s_name);
  fseek(f,s->header->s_relptr,SEEK_SET);
  for (i=0;i<s->header->s_nreloc;i++) {
    fread(&temp,RELSZ,1,f);
    sign("relocation type=%i, vaddr=%x, symbol %i\n",
	 temp.r_type,temp.r_vaddr,temp.r_symndx);
    if (temp.r_type==RELOC_ADDR32) {
      /* absolute relocation : adding target */
      //#ifndef __MOD_RELOCATION__
      /* in KMOD, we use linked binaries - so relocations are already done */
      val = coff_symbolvalue(sum,temp.r_symndx);
      sign("  RELOC_ADDR: symbol value %x - offset= %x\n",val,
	   temp.r_vaddr-s->base);
      sign("  old content was %x -- relocated to %x\n",
	   *((ulong*)(s->data+(temp.r_vaddr-s->base))),
	   *((ulong*)(s->data+(temp.r_vaddr-s->base)))+target + val);
      *((ulong*)(s->data+(temp.r_vaddr-s->base)))+=target+val;
      s->relocs=lCons(temp.r_vaddr,s->relocs);
      s->nbreloc++;
      //#else
      /* in PRG, relocation are usually still to be performed . . . 
	 if (idx>=0 && sum->symbols[idx].addr!=-1) {
	 coffSymTable *sm=sum->symbols+idx;
	 sign("  symbol %s [%x] scn=%i",sm->name,sm->addr,sm->section);
	#endif
      */
    } else {
      /* relative relocation : just linking. */
      sign("  old value was %x -- no relocation is necessary\n",
	   *((ulong*)(s->data+temp.r_vaddr)));

    }
  }
  sign("%i relocations kept\n",s->nbreloc);
  leave();
}
