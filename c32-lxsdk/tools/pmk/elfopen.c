/********
 ** Input ELF file processing
 **------
 ** Last change: pype@21.02.01 : _init & _reset symbols support
 ** pype@8.3.1 : detecting unresolved (misspelled) symbols.
 ** pype@27.2.6: report number of symbols in 'info'.
 ********/

#define __NEEDS_EXECUTABLE_FILE__
#define __NEEDS_AOUT_HEADER__
#define __NO_STD_TYPES__
#include <stdlib.h>
#include <strings.h>
#define AUTOSIZE 0
#include "global.h"
#include <sys/kdsdef.h>

#include "elf2sfs.h"
#include "summary.h"

#define DBELF 1024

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

//! Opens the elf file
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

#ifdef PORTED

//! returns the name of a ELF symbol
/*! warning : names are truncated to 256 bytes.
 */
static char *elf_symbolname(FILE* f,SYMENT *s)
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
    fread(csn_buf,1,256,f);
    csn_buf[255]=0;
    t=(char *)calloc(strlen(csn_buf)+1,1);
    strcpy(t,csn_buf);
    fseek(f,here,SEEK_SET);
  }
  return t;

}
#endif
//! extract the adress of a symbol
static ulong elf_symbolvalue(summary *sum, int idx)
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
/**static SymTable* elf_loadsymbols(FILE *f,ulong offset, ulong nb, 
   ulong base[], int nscn, 
			       koList **externs)
*/
/*sum->symbols=elf_loadsymbols(f,symp,symn,sum->sectionsBase,sum->nbSections,
  &(sum->unresolved));
*/
//      elf_loadsymbols(f,sect,elfsections+sect->sh_link,sum);
SymTable* elf_loadsymbols(FILE *f,Elf32_Shdr *symtab,Elf32_Shdr *strtab,
				 summary *sum)
{
#ifndef PORTED
  SymTable *tgt;
  char *strings=NULL;
  koList *unresolved=NULL;
  Elf32_Sym temp;
  int i,j;
  enter(DBFILE,"elf::loadSymbols");
  
  sign("loading %i bytes string table in memory ...", strtab->sh_size);
  strings=calloc(strtab->sh_size,1);
  fseek(f,strtab->sh_offset,SEEK_SET);
  if (fread(strings,1,strtab->sh_size,f)!=strtab->sh_size) readError();
  
  sign("allocating memory for %i symbols...\n", symtab->sh_size/symtab->sh_entsize);
  tgt=(SymTable *)calloc(sizeof(SymTable),symtab->sh_size/symtab->sh_entsize);
  sign("moving to table...\n");
  fseek(f,symtab->sh_offset,SEEK_SET);

  for (i=0;i<symtab->sh_size/symtab->sh_entsize;i++) {
    if (fread(&temp,1,sizeof(temp),f)!=sizeof(temp)) readError();
    sign("%i : \t%x\t (%i) class=%i\t",
	 i,temp.st_value,temp.st_shndx,temp.st_info);

    tgt[i].name=(temp.st_name?strings+temp.st_name:"**NONAME**");
    tgt[i].fromsection=temp.st_shndx;
    sign("\"%s\"\t",tgt[i].name);

    tgt[i].addr=INVALID_ADDR;

    switch(ELF32_ST_TYPE(temp.st_info)){
    case STT_NOTYPE:
      // externs have TYPE = NOTYPE and BIND = GLOBAL
      if (temp.st_info==0) {
	sign("-- informative only --\n");
	break;
      }
    case STT_OBJECT:
    case STT_FUNC:
      if (temp.st_shndx>0 && temp.st_shndx<=sum->nbSections && 
	  (ELF32_ST_BIND(temp.st_info)==STB_GLOBAL||
	   ELF32_ST_BIND(temp.st_info)==STB_WEAK)) {
	sign("\tbase@%x",sum->sectionsBase[temp.st_shndx]);
	//	if (!(temp.e_sclass==C_STAT && temp.e_type==T_NULL))
	tgt[i].addr=sum->sectionsBase[temp.st_shndx]+temp.st_value;
	//	else tgt[i].addr=temp.e_value; // section ;)
	sign("<%x>\n",tgt[i].addr);
      } else {
	//	sign("Elf32_Sym [%ac]",sizeof(temp), &temp);
	/*if(!App.autoImported) {*/
	  fprintf(stderr,"unexpected extern symbol [%s] (section %i)\n",
		  tgt[i].name,temp.st_shndx);
	  App.errors++;
	  /*	} else {
		unresolved=lCons(i,unresolved);
		sign("left for KDS autolink\n");
		}*/
	break;
      case STT_SECTION:
	if (temp.st_shndx>sum->nbSections && temp.st_shndx!=65521) {
	  fprintf(stderr,"weird symbol %s (section %i)\n",
		  tgt[i].name,temp.st_shndx);
	  App.errors++;
	}
	if (temp.st_shndx!=65521)
	  tgt[i].addr=sum->sectionsBase[temp.st_shndx];
	break;
      case STT_FILE:
	if (temp.st_shndx!=65521)
	  fprintf(stderr,"dunno what to do with %s related to section %i\n",
		  tgt[i].name, temp.st_shndx);
	break;
      }
      /*
          else if (temp.st_shndx==0 && strncmp(tgt[i].name,".file",5) &&
	     strncmp(tgt[i].name,".absolut",8)) {
      */
    }
    //    sign("\taux = %i",temp.e_numaux);
    //    fseek(f,(long)temp.e_numaux*sizeof(SYMENT),SEEK_CUR);
    //    *externs=unresolved;
    //    sign("\n");
  }
  sign("symbol table completed\n");
  sum->nbsymbols=i;
  sum->symbols=tgt;
  sum->unresolved=unresolved;
  leave();
  return tgt;
#else
  return NULL;
#endif
}

/**
 * load a whole section (data bits) plus header in memory.
 */
static SectionInfo *elf_loadsection(FILE *f,Elf32_Shdr *s, char *strs)
{
  SectionInfo *me=(SectionInfo*)calloc(sizeof(SectionInfo),1);
  void* data;
  long currPos;

  enter(DBFILE,"elf::loadSection");

  sign("loading section %s...\n",strs+s->sh_name);
  sign("  load location is %x\n",s->sh_addr);
  me->base=s->sh_addr;
  sign("  size is %x\n",s->sh_size);
  me->size=s->sh_size;
  me->name=strs+s->sh_name;
  if (s->sh_type==SHT_PROGBITS) {
    sign("reading raw datas...\n");
    data=(void*)calloc(1,me->size);
    fseek(f,s->sh_offset,SEEK_SET);
    if (fread(data,1,me->size,f)!=me->size) readError();
  }
  else {
    sign("no datas in BSS section\n");
    data=NULL;
  }

  me->data=data;
  sign("keeping a copy of the whole information.\n");
  
  //  me->header=(void*)calloc(SCNHSZ,1);
  //  memcpy(me->header,s,SCNHSZ);
  //  sign("moving back to sections\n");
  me->header=s;
  //  fseek(f,currPos,SEEK_SET);

  leave();

  return me;
}

/*
  static void elf_loadrelocs(FILE* f, Elf32_Shdr *rel, Elf32_Shdr *bits,
  SectionInfos *infos)
  {
  int i;
  Elf3232_Rel temp;
  enter(DBSUB,"elfSection::loadRelocs");
  
  sign("moving to relocations\n");
  fseek(f,rel->offset,SEEK_SET);
  infos->nbreloc=rel->sh_size/rel->sh_entsize;
  sign("%i relocations to be processed:");
  for (i=0;i<infos->nbreloc;i++) {
  if (fread(&temp,sizeof(temp),1,f)!=1) readError();
  
  }
  
  leave();
  }
*/

//! generates a summary of a given ELF file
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
  ulong symn;     // how many symbols are there ?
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
  sign("entry @ %x,",sum->entry);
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
    char *name=secnames+sect->sh_name;
    sign("\nsection %i :",i);

    sum->sectionsBase[i]=sect->sh_addr;
    sign("name = %s, flags=%x ",secnames+sect->sh_name,sect->sh_flags);
    switch(sect->sh_type) {
    case SHT_PROGBITS: {
      if (!strcmp(name,".data")) {
	sign("-- DATA SECTION FOUND\n");
	sum->data=elf_loadsection(f,sect,secnames);
	sum->data->scnno=i;
      } else if (!strcmp(name,".text")) {
	sign("-- TEXT SECTION FOUND\n");
	sum->text=elf_loadsection(f,sect,secnames);
	sum->text->scnno=i;
      } else if (!strcmp(name,".link")) {
	sign("-- LINK SECTION FOUND\n");
	sum->link=elf_loadsection(f,sect,secnames);
	sum->link->scnno=i;
      } else if (!strcmp(name,".comment")) {
	sign("ignoring .comment section\n");
      }

      else error("unknown section %s carrying program bits!",name);
      break;
    }
    case SHT_RELA:
      error("unexpected RELA section");
      break;
    case SHT_REL:
     {
      char *sname=secnames+elfsections[sect->sh_info].sh_name;
      sign("found relocations for section [%s]\n",sname);
      if (!strcmp(sname,".data")) {
	sum->data->relocshdr=sect;
	//elf_loadrelocs(f,sect,elfsections+sect->sh_link,sum->data);
      }
      else if (!strcmp(sname,".text")) {
	sum->text->relocshdr=sect;
	//	elf_loadrelocs(f,sect,elfsections+sect->sh_link,sum->text);
      }
      else if (!strcmp(sname,".link")) {
	sum->link->relocshdr=sect;
	//	elf_loadrelocs(f,sect,elfsections+sect->sh_link,sum->link);
      }
      else if (!strcmp(sname,".comment")) {
	sign("ignoring .comment section\n");
      }
      else error("unknown section carrying relocations!");
      break;
    }
    case SHT_NOBITS: 
      if (!strcmp(name,".bss")) {
	sign("-- BSS SECTION FOUND\n");
	sum->bss=elf_loadsection(f,sect,secnames);
      }
      break;
    case SHT_SYMTAB:
      sign("-- loading symbols ...");
      elf_loadsymbols(f,sect,elfsections+sect->sh_link,sum);
      symn=sect->sh_size/sect->sh_entsize;
      break;
    }
  }

#ifdef __MODULE_PROCESSING__  
  sign("looking for init/reset");
  for (i=0;i<symn;i++) {
    sign("(%s)\n",sum->symbols[i].name);
    if (sum->symbols[i].name) {
      if (strcmp(sum->symbols[i].name,MOD_INIT_MAGIC)==0){
        sum->init=elf_symbolvalue(sum,i);
        sign("_init symbol found @ %x\n",sum->init);
        sign("modifying moduleLinkInfos (init = %x, location = %x",
	    sum->init,sum->location);
	if (sum->entry<sum->link->base)
	  fatal("entry point out of link section\n (possible cause: exports.c was empty or wasn't generated)");
        ((struct kdefModule*)(sum->link->data+(sum->entry - sum->link->base)))
	  ->init=(void*)sum->init+App.target;
        sign("adding a relocation in list");
	sum->link->relocs=lCons(sum->entry+MOD_INIT_OFFSET,sum->link->relocs);
	sum->link->nbreloc++;
	anykey();
      }
      else if(strcmp(sum->symbols[i].name,MOD_RESET_MAGIC)==0){
        sum->reset=elf_symbolvalue(sum,i);
        sign("_init symbol found @ %x\n",sum->reset);
        sign("modifying moduleLinkInfos");
        ((kdefModule*)(sum->link->data+(sum->entry - sum->link->base)))
	  ->reset=(void*)sum->reset+App.target;
        sign("adding a relocation in list");
	sum->link->relocs=lCons(sum->entry+MOD_RESET_OFFSET,sum->link->relocs);
	sum->link->nbreloc++;
      }
      else sign(".");
    }
  }
#endif
  sign("done\n");
  
  leave();
  return sum;
  }  

//#ifdef PORTED
//! do what has to be done in order to add a relocation entry to the symbol
/*! - checks that the offset is not too big for 'next' encoding
 *  - checks that 'next' is not too big too.
 */ 
static void elf_relocate_external(summary *sum, SectionInfo *s,
				  Elf32_Rel r, SymTable *sym)
{
  union {
    struct kmodXReloc xr;
    ulong d;
  } place = {d:0};

  enter(DBSUB,"elf::external");
  /*  convert(sym->name,sym); */
  sign("converted name %s: done\n",sym->name);

  if (r.r_offset > s->size) {
    fprintf(stderr,
	    "error: relocation for symbol %s at %x is out of section %s\n",
	    sym->name, r.r_offset, s->name);
  }
  place.d=*((ulong*)(s->data+(r.r_offset/* - s->base*/)));
  sign("reloc offset is %x in section %s [val=%x]\n",
       (r.r_offset), s->name, place.d);
  if ((place.xr.next != 0 && place.xr.next != -1) || 
      place.xr.offset == -0x800) {
    fprintf(stderr,
	    "error: relocation for symbol %s at %x has too big offset %x\n",
	    sym->name,r.r_offset,place.d);
    App.errors++;
  } else 
    if (sym->relocs>(1<<(32-OFFSET_BITSIZE))) {
      fprintf(stderr,"error: module too large !");
      App.errors++;
    } else {
      place.xr.next=sym->relocs;
      sym->relocs=r.r_offset+s->base;
      *((ulong*)(s->data+(r.r_offset/* - s->base*/)))=place.d;
    }
  leave();
}

/*! This is for external symbols that have a PC-relative relocation.
 *  as we don't want modules to jump into the middle of a function, 
 *  target address (relative) must be 0 (don't forget the jump is 
 *  taken with IP already incremented, hence the "+sizeof(ulong)"
 */
static void elf_relocate_external_relative(summary *sum, SectionInfo *s,
			    Elf32_Rel r, SymTable *sym)
{
  union {
    struct kmodXReloc xr;
    ulong d;
  } place = {d:0};

  enter(DBSUB,"elf::external(r)");
  /* convert(sym->name,sym); */
  place.d=*((ulong*)(s->data+(r.r_offset /*- s->base*/)));
  sign("reloc offset is %x in section %s [val=%x]\n",
        r.r_offset, s->name, place.d);
  if (((int) place.d+sizeof(ulong))!=0) {
    fprintf(stderr,"error: invalid relative relocation to %s + %x\n"
	    "   target address is %x in section %s (start @%x)\n"
	    ,  sym->name,r.r_offset + (int) place.d
	    ,  r.r_offset, s->name, s->base);
    App.errors++;
  } else {
    if (sym->relocs>(1<<(32-OFFSET_BITSIZE))) {
      fprintf(stderr,"error: module too large !");
      App.errors++;
    } else {
      place.xr.offset=0x800;
      place.xr.next=sym->relocs;
      sym->relocs=r.r_offset+s->base;
      *((ulong*)(s->data+r.r_offset))=place.d;
    }
  }
  leave();
}
//#endif


//! relocates a section
/*! Symbols belonging to section 0 (extern) will of course not be relocated.
 *  Instead, relocation addresses will be reported to the symbol's description
 *  structure
 */
void elf_relocate(FILE* f,summary *sum,SectionInfo *s,ulong target) {
  int i;
  Elf32_Rel temp;

  static char *reloc_modes[]={
    "NONE","32","PC32","GOT32","PLT32","COPY",
    "GLOB_DAT","JMP_SLOT","RELATIVE","GOTOFF","GOTPC"
  };

  enter(DBELF,"elf::relocate");

  sign("-----  RELOCATING SECTION IMAGE %x (base=%x)----\n",s,s->base);
  if (!s->relocshdr) {
    sign("nothing to be done\n");
    leave();
    return;
  }
  fseek(f,s->relocshdr->sh_offset,SEEK_SET);
  for (i=0;i<s->relocshdr->sh_size/s->relocshdr->sh_entsize;i++) {
    fread(&temp,sizeof(Elf32_Rel),1,f);
    sign("relocation type=%i, vaddr=%x, symbol %i\n",
	 ELF32_R_TYPE(temp.r_info),
	 temp.r_offset,
	 ELF32_R_SYM(temp.r_info));
    if (sum->symbols[ELF32_R_SYM(temp.r_info)].fromsection!=0) {
      /* regular relocation */
      ulong sv = elf_symbolvalue(sum,ELF32_R_SYM(temp.r_info));
      switch(ELF32_R_TYPE(temp.r_info)) {
      case R_386_32: {
	/* absolute relocation : adding target. */
	sign("  old value was %x -- relocated to %x\n",
	     *((ulong*)(s->data+(temp.r_offset))),
	     *((ulong*)(s->data+(temp.r_offset)))+target+sv);
	*((ulong*)(s->data+(temp.r_offset)))+=target+sv;
	s->relocs=lCons(s->base+temp.r_offset,s->relocs);
	s->nbreloc++;
	break;
      }
      case R_386_PC32: {
      	/* relative relocation : just linking. */
	sign("  old value was %x -- linked to %x\n",
	     *((ulong*)(s->data+temp.r_offset)),
	     *((ulong*)(s->data+temp.r_offset)) + sv - 
	     (temp.r_offset + s->base)
	     
	     );
	*((ulong*)(s->data+temp.r_offset))+=sv -(temp.r_offset+s->base);

	break;
      }
      default:
	sign("  unrecognized relocation mode %s.\n",
	     reloc_modes[ELF32_R_TYPE(temp.r_info)]);
	error(" invalid relocation mode");
	break;
      }
    } else {
      sign("-- detected relocation to an external symbol"
	   " [oldval=%x]",*((ulong*)(s->data+temp.r_offset)));
      switch(ELF32_R_TYPE(temp.r_info)) {
      case R_386_32:
	elf_relocate_external(sum,s,temp,
			      sum->symbols+ELF32_R_SYM(temp.r_info));
	break;
      case R_386_PC32:
	elf_relocate_external_relative(sum,s,temp,
				       sum->symbols+ELF32_R_SYM(temp.r_info));
	break;
      default:
	sign("  unrecognized relocation mode %s.\n",
	     reloc_modes[ELF32_R_TYPE(temp.r_info)]);
	error(" invalid relocation mode");
	break;
      }
	
    }
  }
  sign("%i relocations kept\n",s->nbreloc);
  leave();
}

#endif

