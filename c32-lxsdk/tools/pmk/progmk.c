/************************************************************************
 ** the ModMaker                                                       **
 **--------------------------------------------------------------------**
 ** Produces a Clicker module out of a "special" DjGpp COFF file       **
 ** Last Changes : pype - 28.06.01 - check synchronous/asynchronous    **
 ***********************************************************************/
#define __TOOLS__
#include "global.h"
#include "coff.h"
#include "coffinfo.h"
#include <mem/prog.h>
#include <file/program.h>

struct prog_entry init_table[]={
   {PROG_MEMOBJ,{mo:{
	_class:{name:"PROG"},
	params: PRGHSZ + 8, /* don't forget to add init_tab_size * PRGESZ */
	target:-1,
     }}
   },
   {PROG_LOAD,{load:{ // this is for code
	target: 0
     }}
   },
   {PROG_LOAD,{load:{ // and this is for datas
	target: 0

     }}
   },
   {PROG_THREAD,{thread:{
	template_name: PRGHSZ, /* don't forget to add init_tab_size * PRGESZ */
	namelen:8,
     }}
   },
   {PROG_END},
};

int init_table_size=5;

struct progInit pip;

struct prog_header hdr;


void prgBuildHeader(coffsummary *sum) {
  enter(DBSUB,"prg::buildHeader");

  hdr.sfs=(struct sfsHeader){
    magic:SFS_PROGRAM_MAGIC,
    lsize:0,
    alloc:0,
    entry:sizeof(struct prog_header)
  };

  hdr.version=(version){
    major:PROG_VERSION_MAJOR,
    minor:PROG_VERSION_MINOR
  };
  hdr.base=App.base;

  leave();
}

#define pageup(x) ((x%4096)==0?x/4096:(x/4096)+1)

void prgBuildPip(coffsummary* sum)
{
  enter(DBSUB,"prg::buildPIP");


  pip.csize=pageup(sum->text->size);
  sign("csize=%x\n",pip.csize);
  pip.psize=
    (sum->text?pageup(sum->text->size):0) + 
    (sum->data?pageup(sum->data->size):0) +
    (sum->bss?pageup(sum->bss->size):0);
  sign("psize=%x\n",pip.psize);
  sign("base\n");
  pip.base=App.base;
  pip.wsize=App.work;
  pip.asize=App.access;

  pip.dpl=3;
  pip.flags=0;
  pip.ldt=0;

  leave();
}

prgFindEntryPoint(coffsummary* sum)
{ 
  int i;
  
  enter(DBSUB,"prg::entry");
  sign("looking for init/reset");
  for (i=0;i<sum->nbsymbols;i++) {
    sign("(%s)\n",sum->symbols[i].name);
    if (sum->symbols[i].name) {
      if (strcmp(sum->symbols[i].name,App.entry)==0){
	sign("entry point symbol '%s' found @ %x\n",App.entry,sum->symbols[i].addr);
	init_table[3].data.thread.entry_point=sum->symbols[i].addr;

	anykey();
      }
      else sign(".");
    }
  }
  sign("done\n");
}

void prgBuildList(coffsummary* sum)
{
  int offset = PRGHSZ+8+sizeof(progInit);

  enter(DBSUB,"prg::buildIlist");

  if (!sum->data)
        init_table_size--;
  offset+=PRGESZ*init_table_size;

  init_table[1].data.load.start=offset;
  init_table[1].data.load.size=sum->text->size;
  if (sum->data) {
  	init_table[2].data.load.start=offset+sum->text->size;
  	init_table[2].data.load.size=sum->data->size;
  	init_table[2].data.load.target=pip.csize*4096;
  } else {
	init_table[2] = init_table[3];
	init_table[3] = init_table[4];
  }
  init_table[0].data.mo.params+=init_table_size*PRGESZ;
  init_table[init_table_size-2].data.thread.template_name+=
	init_table_size*PRGESZ;
  leave();
}

void prgWriteHeader(FILE *f)
{
  fwrite(&hdr,PRGHSZ,1,f);
  fwrite(&init_table,PRGESZ,init_table_size,f);
  fwrite("program",1,8,f);
  fwrite(&pip,sizeof(progInit),1,f);
}


#define writeError() error("error writing output file")

void mod_writeraw(FILE *f,coffSectionInfo* info)
{
  int wrote;
  enter(DBSUB,"mod::writeRaw");
  sign("writing %i bytes of pure data...",info->size);
  wrote=fwrite(info->data,1,info->size,f);
  sign("wrote %i/%i\n",wrote,info->size);
  leave();
}

void mod_writereloc(FILE *f,coffSectionInfo* info)
{
  int i=0;
  ulong temp;
  koList *w;
  enter(DBSUB,"mod::writereloc");
  for (w=info->relocs;w;w=w->next) {
    temp=(ulong)w->data;
    if (fwrite(&temp,sizeof(ulong),1,f)!=1) writeError();
    sign(".");
    i++;
  }
  sign("wrote %i relocs on %i",i,info->nbreloc);
  if (i!=info->nbreloc) error("relocations numbers mismatch");
  leave();
}

//--------------------------------------------------------------------
// Main routine
// usage: mkcoff <input file> <output file> <initial position>
//--------------------------------------------------------------------
main(int argc, char *argv[])
{
  coffsummary *infos=NULL;
  unsigned int location;
  clpProcess(App.options,(clpArg){argc,argv});
  enter(DBMAIN,"main");
  init();
  App.inFile=coff_open(App.inName);
  if (location) sign("the program will be relocated at %x\n",location);
  else sign("no relocation needed\n");
  infos=coff_analyse(App.inFile);

  //  mod_check(infos);

  if (! infos->text) error("no .text section found !!");

  sign("building headers\n");
  prgBuildHeader(infos);
  prgBuildPip(infos);
  /** warning! scnno is already decremented !*/
  sign("calculating new section offsets\n");
  if (infos->text)
    infos->sectionsBase[infos->text->scnno]=0;
  if (infos->data) 
    infos->sectionsBase[infos->data->scnno]=pip.csize*4096;
  if (infos->bss)
    infos->sectionsBase[infos->bss->scnno]=  
      ((infos->text?pageup(infos->text->size):0) + 
       (infos->data?pageup(infos->data->size):0))*4096;

  sign("loading symbols table ...\n");
  infos->symbols=(coffSymTable*)
    coff_loadsymbols(App.inFile,
		     infos->coffhead.f_symptr,
		     infos->coffhead.f_nsyms,
		     infos->sectionsBase,
		     infos->nbSections);

  /** this is because the file isn't linked. */
  if (infos->data) 
    infos->data->base=0;
  if (infos->text) 
    infos->text->base=0;

  sign("relocating...\n");
  if (infos->text) 
	coff_relocate(App.inFile,infos,infos->text,0);
  if (infos->data)
	coff_relocate(App.inFile,infos,infos->data,0);
/*  if (infos->bss)
	coff_relocate(App.inFile,infos,infos->bss,pip.csize*4096);
*/
  if (App.errors){
	fclose(App.outFile);
	remove(App.outName);
	fprintf(stderr,"%i pending errors...\n",App.errors);
	error("external references remaining");
  }


  prgBuildList(infos);

  sign("writing output file:\n");

  prgWriteHeader(App.outFile);


  if (infos->text) mod_writeraw(App.outFile,infos->text);
  if (infos->data) mod_writeraw(App.outFile,infos->data);

  fclose(App.outFile);
  
  leave();
  exit(0);

}
