/********
 ** Input COFF file processing
 **------
 ** Last change: pype@21.02.01 : _init & _reset symbols support
 ** pype@8.3.1 : detecting unresolved (misspelled) symbols.
 ********/

#define __NEEDS_EXECUTABLE_FILE__
#define __NEEDS_AOUT_HEADER__
#define AUTOSIZE 0
#include "global.h"
#include "coff.h"
#include <sys/kdsdef.h>
#include "modmaker.h"


#ifdef __USING_ELF__

#define readError() error("error reading input file")
typedef Elf32_Ehdr EFhead;
EFhead elfhead;


int elfCheckHeader(Elf32_Ehdr *h)
{
  int err=ER_OK;;

  enter(DBSUB,"elf::check Header");
  sign("header : [%ac]",sizeof(Elf32_Ehdr),h);
  if (strncmp(h->e_ident, ELFMAG,4)) err=ER_MAGIC;
  if (h->e_type!= ET_REL) err=ER_BADCLASS;
  if (h->e_machine != EM_386) err=ER_BADMACHINE;
  if (h->e_version != EV_CURRENT) err=ER_VERSION;
  leave();
  return err;
}

//! Opens the coff file
/*! This will open the file *name, reads the headers and checks
 *  the magic fields
 */ 
FILE *elf_open(char *name){
  FILE *f;

  enter(DBSUB,"open file");
  f=fopen(name,"rb");
  if (!f) error ("cannot open input file");     // woops. no input file
  if (fread(&elfhead,sizeof(EFhead),1,f)!=1)  readError();
  if (elfCheckHeader(&elfhead)!=ER_OK)
    error("bad file format (I386 required)");
  leave();
  return f;
}

char csn_buf[256];

//! returns the name of a COFF symbol
/*! warning : names are truncated to 256 bytes.
 */
static char *elf_symbolname(FILE* f,SYMENT *s)
{
#ifdef PORTED
  char *t;
  if (s->e.e.e_zeroes) {  /* inlined name */
    t=(char *)calloc(E_SYMNMLEN+1,1);
    strncpy(t,s->e.e_name,E_SYMNMLEN);
    t[E_SYMNMLEN]=0;
  } else {  /* remote name */
    long here=ftell(f);
    fseek(f,coffhead.f_symptr+(sizeof(struct external_syment)
	   *coffhead.f_nsyms)+s->e.e.e_offset,SEEK_SET);
    fread(csn_buf,1,256,f);
    csn_buf[255]=0;
    t=(char *)calloc(strlen(csn_buf)+1,1);
    strcpy(t,csn_buf);
    fseek(f,here,SEEK_SET);
  }
  return t;
#else
  return "WARNING! symbol name reader not yet implemented";
#endif
}

//! extract the adress of a symbol
static ulong coff_symbolvalue(summary *sum, int idx)
{
  if(idx>=0 && sum->symbols[idx].addr!=-1)
    return sum->symbols[idx].addr;
  else {
    fprintf(stderr,"error: relocation to a bad symbol %s",sum->symbols[idx].name);
    App.errors++;
  }
}

//! loads the symbol table.
/*! Together with the loading of the symbols, we perform pre-relocation of
 *  the symbols values according to the relative positions of the sections.
 *  \note: unlike the program maker opener, this one assumes that the file
 *     has *already* be linked.
 *  \note: only static symbols will be processed that way.
 *
 *  \param offset: file pointer of the symbols table (from the file header)
 *  \param nb: amount of entries in the table (from the file header too)
 *  \param base: holds the virtual address of each section, used for reloc.
 *  \param externs: pointer that will receive the list of unresolved symbols.
 */
static SymTable* elf_loadsymbols(FILE *f,ulong offset, ulong nb, 
			       ulong base[], int nscn, 
			       koList **externs)
{
#ifdef PORTED
  SymTable *tgt;
  koList *unresolved=NULL;
  SYMENT temp;
  int i,j;
  enter(DBFILE,"coff::loadSymbols");
  sign("allocating memory...\n");
  tgt=(SymTable *)calloc(sizeof(SymTable),nb);
  sign("moving to table...\n");
  fseek(f,offset,SEEK_SET);


  for (i=0;i<nb;i+=(temp.e_numaux+1)) {
    fread(&temp,sizeof(SYMENT),1,f);
    sign("%i : \t%x (%i) class=%i\t",i,temp.e_value,temp.e_scnum,temp.e_sclass);

    tgt[i].name=coff_symbolname(f,&temp);
    /** new **/
    tgt[i].fromsection=temp.e_scnum;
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
	if (!(temp.e_sclass==C_STAT && temp.e_type==T_NULL))
	  tgt[i].addr=base[temp.e_scnum-1]+temp.e_value;
	else tgt[i].addr=temp.e_value; // section ;)
	sign("<%x>",tgt[i].addr);
	break;
      }
    }
    else if (temp.e_scnum==0 && strncmp(tgt[i].name,".file",5) &&
	     strncmp(tgt[i].name,".absolut",8)) {
      if(!App.autoImported) {
      	fprintf(stderr,"unexpected extern symbol [%s] (section %i)\n",
		tgt[i].name,temp.e_scnum);
	App.errors++;
      } else {
	unresolved=lCons(i,unresolved);
      }
    }
    sign("\taux = %i",temp.e_numaux);
    fseek(f,(long)temp.e_numaux*sizeof(SYMENT),SEEK_CUR);
    *externs=unresolved;
    sign("\n");
  }
  leave();
  return tgt;
#else
  return NULL;
#endif
}

/**
 * load a whole section (data bits) plus header in memory.
 */
static SectionInfo *elf_loadsection(FILE *f,Elf32_Shdr *s)
{
  SectionInfo *me=(SectionInfo*)calloc(sizeof(SectionInfo),1);
  void* data;
  long currPos;
#ifdef PORTED
  enter(DBFILE,"coff::loadSection");
  sign("keeping old position\n");
  currPos=ftell(f);
  sign("loading section %s...\n",s->s_name);
  sign("  load location is %x\n",s->s_paddr);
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
    
  me->header=(void*)calloc(SCNHSZ,1);
  memcpy(me->header,s,SCNHSZ);
  sign("moving back to sections\n");
  fseek(f,currPos,SEEK_SET);
  leave();
#endif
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
summary *elf_analyse(FILE *f)
{
  ushort nbs;          // how much SECTIONS do we have (?)
  ulong symp,symn;     // where are symbols and how many are they ?
  summary *sum;
  int i;

  Elf32_Shdr *elfsections=NULL;
  char *secnames=NULL;

  enter(DBSUB,"analyse input elf file");

  sum=(summary*)calloc(sizeof(summary),1);
  sum->entry=elfhead.e_entry;
  sum->init=INVALID_ADDR;
  sum->reset=INVALID_ADDR;

  sign("------ ANALYSING HEADER --------\n");
  nbs=elfhead.e_shnum;
  sum->nbSections=nbs;
  sum->sectionsBase=(ulong*)calloc(sizeof(ulong),nbs);

  sign("loading %i sections from address %x\n",nbs,elfhead.e_shoff);  
  if (nbs<2) error("invalid number of sections");

  elfsections=calloc(sizeof(Elf32_Shdr),nbs);
  fseek(f,elfhead.e_shoff,SEEK_SET);
  if (!elfhead.e_shoff || fread(elfsections,sizeof(Elf32_Shdr),nbs,f)!=nbs) 
    error("cannot read sections table");
  
  sign("loading section names...\n");
  {
    Elf32_Shdr *scnstr=elfsections+elfhead.e_shstrndx;
    sign("strtab = [%ac]\n",sizeof(Elf32_Shdr),scnstr);
    if (scnstr->sh_type!=SHT_STRTAB) 
      error("sections names not in a string table.");
    secnames=calloc(scnstr->sh_size,1);
    fseek(f,scnstr->sh_offset,SEEK_SET);
    if (fread(secnames,1,scnstr->sh_size,f)!=scnstr->sh_size) readError();
  }

  if (elfhead.e_type!=ET_REL) 
    error("module input should be a relocatable non-shared object");
  
  /**/
  sign("--- INSPECTING SECTIONS HEADERS ---\n");
  for (i=0;i<nbs;i++) {
    Elf32_Shdr *sect=elfsections+i;
    sign("\nsection %i :",i);

    sum->sectionsBase[i]=sect->sh_addr;
    sign("name = %s, flags=%x ",secnames+sect->sh_name,sect->sh_flags);
    if (sect->sh_type==SHT_PROGBITS) {
      char *name=secnames+sect->sh_name;
      if (!strcmp(name,".data")) {
	sign("-- DATA SECTION FOUND\n");
	sum->data=elf_loadsection(f,sect);
      }
      else if (!strcmp(name,".text")) {
	sign("-- TEXT SECTION FOUND\n");
	sum->text=elf_loadsection(f,sect);
      }
      else if (!strcmp(name,".bss")) {
	sign("-- BSS SECTION FOUND\n");
	sum->bss=elf_loadsection(f,sect);
      }
      else if (!strcmp(name,".link")) {
	sign("-- LINK SECTION FOUND\n");
	sum->link=elf_loadsection(f,sect);
      }
      else sign("-- SKIPPING UNKNOWN SECTION\n");
    }

  }
  /*sum->symbols=coff_loadsymbols(f,symp,symn,sum->sectionsBase,sum->nbSections,
    &(sum->unresolved));
  */

  
  sign("looking for init/reset");
  for (i=0;i<symn;i++) {
    sign("(%s)\n",sum->symbols[i].name);
    if (sum->symbols[i].name) {
      if (strcmp(sum->symbols[i].name,MOD_INIT_MAGIC)==0){
        sum->init=coff_symbolvalue(sum,i);
        sign("_init symbol found @ %x\n",sum->init);
        sign("modifying moduleLinkInfos (init = %x, location = %x",
	    sum->init,sum->location);
        ((struct kdefModule*)(sum->link->data+(sum->entry - sum->link->base)))
	  ->init=sum->init+App.target;
        sign("adding a relocation in list");
	sum->link->relocs=lCons(sum->entry+MOD_INIT_OFFSET,sum->link->relocs);
	sum->link->nbreloc++;
	anykey();
      }
      else if(strcmp(sum->symbols[i].name,MOD_RESET_MAGIC)==0){
        sum->reset=coff_symbolvalue(sum,i);
        sign("_init symbol found @ %x\n",sum->reset);
        sign("modifying moduleLinkInfos");
        ((kdefModule*)(sum->link->data+(sum->entry - sum->link->base)))
  	->reset=sum->reset+App.target;
        sign("adding a relocation in list");
	sum->link->relocs=lCons(sum->entry+MOD_RESET_OFFSET,sum->link->relocs);
	sum->link->nbreloc++;
      }
      else sign(".");
    }
  }
  sign("done\n");
  
  leave();
  return sum;
}  

#ifndef __PORTED__
//! do what has to be done in order to add a relocation entry to the symbol
/*! - checks that the offset is not too big for 'next' encoding
 *  - checks that 'next' is not too big too.
 */ 
static void coff_relocate_external(summary *sum, SectionInfo *s,
			    RELOC r, SymTable *sym)
{
  union {
    struct kmodXReloc xr;
    ulong d;
  } place = {d:0};

  enter(DBSUB,"coff::external");
  convert(sym->name,sym);
  place.d=*((ulong*)(s->data+(r.r_vaddr - s->base)));

  if ((place.xr.next != 0 && place.xr.next != -1) || 
      place.xr.offset == -0x800) {
    fprintf(stderr,"error: relocation for symbol %s at %x has too big offset %x",
	    sym->name,r.r_vaddr,place.d);
    App.errors++;
  } else 
    if (sym->relocs>(1<<(32-OFFSET_BITSIZE))) {
      fprintf(stderr,"error: module too large !");
      App.errors++;
    } else {
      place.xr.next=sym->relocs;
      sym->relocs=r.r_vaddr;
      *((ulong*)(s->data+(r.r_vaddr - s->base)))=place.d;
    }
  leave();
}

/*! This is for external symbols that have a PC-relative relocation.
 *  as we don't want modules to jump into the middle of a function, 
 *  target address (relative) must be 0 (don't forget the jump is 
 *  taken with IP already incremented, hence the "+sizeof(ulong)"
 */
static void coff_relocate_external_relative(summary *sum, SectionInfo *s,
			    RELOC r, SymTable *sym)
{
  union {
    struct kmodXReloc xr;
    ulong d;
  } place = {d:0};

  enter(DBSUB,"coff::external(r)");
  convert(sym->name,sym);
  place.d=*((ulong*)(s->data+(r.r_vaddr - s->base)));

  if ((r.r_vaddr + (int) place.d+sizeof(ulong))!=0) {
    fprintf(stderr,"error: invalid relative relocation to %s + %x",
	    sym->name,r.r_vaddr + (int) place.d);
    App.errors++;
  } else {
    if (sym->relocs>(1<<(32-OFFSET_BITSIZE))) {
      fprintf(stderr,"error: module too large !");
      App.errors++;
    } else {
      place.xr.offset=0x800;
      place.xr.next=sym->relocs;
      sym->relocs=r.r_vaddr;
      *((ulong*)(s->data+(r.r_vaddr - s->base)))=place.d;
    }
  }
  leave();
}
#endif


//! relocates a section
/*! Symbols belonging to section 0 (extern) will of course not be relocated.
 *  Instead, relocation addresses will be reported to the symbol's description
 *  structure
 */
void elf_relocate(FILE* f,summary *sum,SectionInfo *s,ulong target) {
  int i;
  RELOC temp;
  enter(DBSUB,"coff::relocate");
#ifdef PORTED
  sign("-----  RELOCATING SECTION IMAGE %x ----\n",s);
  fseek(f,s->header->s_relptr,SEEK_SET);
  for (i=0;i<s->header->s_nreloc;i++) {
    fread(&temp,RELSZ,1,f);
    sign("relocation type=%i, vaddr=%x, symbol %i\n",
	 temp.r_type,temp.r_vaddr,temp.r_symndx);
    if (sum->symbols[temp.r_symndx].fromsection!=0) {
      /* regular relocation */
      coff_symbolvalue(sum,temp.r_symndx);
      if (temp.r_type==RELOC_ADDR32) {
	/* absolute relocation : adding target. */
	sign("  old value was %x -- relocated to %x\n",
	     *((ulong*)(s->data+(temp.r_vaddr-s->base))),
	     *((ulong*)(s->data+(temp.r_vaddr-s->base)))+target);
	*((ulong*)(s->data+(temp.r_vaddr-s->base)))+=target;
	s->relocs=lCons(temp.r_vaddr,s->relocs);
	s->nbreloc++;
      } else {
	/* relative relocation : just linking. */
	sign("  old value was %x -- no relocation is necessary\n",
	     *((ulong*)(s->data+temp.r_vaddr)));
      }
    } else {
      sign("detected relocation to an external symbol");
      if (temp.r_type!=RELOC_ADDR32) {
	coff_relocate_external_relative(sum,s,temp,sum->symbols+temp.r_symndx);
      } else {
	coff_relocate_external(sum,s,temp,sum->symbols+temp.r_symndx);
      }
    }
  }
#endif
  sign("%i relocations kept\n",s->nbreloc);
  leave();
}

#endif

