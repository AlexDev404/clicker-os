/************************************************************************
 ** the ModMaker                                                       **
 **--------------------------------------------------------------------**
 ** Produces a Clicker module out of a "special" DjGpp COFF file       **
 **--------------------------------------------------------------------**
 ** License: LGPL (see elf.h)                                          **
 ** Last Changes : pype - 28.06.01 - check synchronous/asynchronous    **
 ** pype : 27.02.06 - allow background threads on command line         **
 ***********************************************************************/
#include <stdlib.h>

#define __TOOLS__
#include "global.h"
#ifdef __USING_COFF__
#include "coff2sfs.h"
#endif
#ifdef __USING_ELF__
#include "elf2sfs.h"
#endif
#ifndef _bin_SectionHeader
#error "no ABI specified, or unknown ABI"
#endif


#include <mem/prog.h>
#include <file/program.h>
#include "summary.h"
#include "segv.h"

struct prog_entry init_table[]={
  { PROG_MEMOBJ, {mo:{
    classname: PRGHSZ + 8,
    params: PRGHSZ + 16, /* don't forget to add init_tab_size * PRGESZ */
    target:-1,
  }}
  },
  { PROG_LOAD, {load:{ // this is for code
    target: 0
  }}
  },
  { PROG_LOAD,{load:{ // and this is for datas
    target: 0
  }}
  },
  { PROG_THREAD,{thread:{
    template_name: PRGHSZ, /* don't forget to add init_tab_size * PRGESZ */
    namelen:8,
  }}
  },
  {PROG_END},
    {PROG_END}, // some extra room for more THREAD entries...
     {PROG_END},
     {PROG_END},
     {PROG_END},
     {PROG_END}, // add more if you increase "MAX_WORKERS" ;)
};

int init_table_size=5;

struct progInit pip;

struct prog_header hdr;


void prgBuildHeader(/*coffsummary *sum*/) {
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

void prgBuildPip(summary* sum)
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

unsigned prgLookup(summary *sum, char *name)
{
   int i;
   sign("looking for '%s' in %i symbols (@%p):",name,sum->nbsymbols,
	sum->symbols);
   for (i=0;i<sum->nbsymbols;i++) {
     //    sign("(%s)\n",sum->symbols[i].name);
    if (sum->symbols[i].name) {
      if (strcmp(sum->symbols[i].name,name)==0){
	sign("entry point symbol '%s' found @ %x\n",name,sum->symbols[i].addr);
	return sum->symbols[i].addr;
      }
      else sign(".");
    }
  }
   error("unable to locate symbol '%s'",name);
}


prgFindEntryPoint(summary* sum)
{ 
  int i;
  
   enter(DBSUB,"prg::entry");
   sign("(init_table[0..%i]: resolving entry point",init_table_size);
   init_table[3].data.thread.entry_point=prgLookup(sum,App.entry);
   sign("resolving worker threads");
   for (i=0;i<App.nworkers;i++) {
      init_table[4+i]=init_table[3];
      init_table[4+i].data.thread.entry_point=prgLookup(sum,App.worker[i]);
      sign("(%s)",App.worker[i]);
   }
   
   sign("done\n");
   leave();
}

void prgBuildList(summary* sum)
{
  int offset = PRGHSZ+16+sizeof(progInit);
  int i;
  enter(DBSUB,"prg::buildIlist");

  sign("init table is %i entries large (pre-offset=%x)\n",
       init_table_size,offset);
  init_table_size+=App.nworkers;
  if (!sum->data)
        init_table_size--;
  offset+=PRGESZ*init_table_size;
  sign("adjusted init table is %i entries large (offset=%x)\n",
       init_table_size,offset);
  
  
  init_table[1].data.load.start=offset;
  init_table[1].data.load.size=sum->text->size;
  if (sum->data) {
  	init_table[2].data.load.start=offset+sum->text->size;
  	init_table[2].data.load.size=sum->data->size;
  	init_table[2].data.load.target=pip.csize*4096;
  } else {
     int i;
     for (i=2;i+1<sizeof(init_table)/sizeof(init_table[0]);i++)
       init_table[i]=init_table[i+1];
     // no data section present. skip it ...
//	init_table[2] = init_table[3];
//	init_table[3] = init_table[4];
  }
   
  init_table[0].data.mo.params+=init_table_size*PRGESZ;
  init_table[0].data.mo.classname+=init_table_size*PRGESZ;
  for (i=0;i<init_table_size;i++)
    if (init_table[i].type == PROG_THREAD)
      init_table[i].data.thread.template_name+=
	init_table_size*PRGESZ;
  leave();
}

void prgWriteHeader(FILE *f)
{
  fwrite(&hdr,PRGHSZ,1,f);
  fwrite(&init_table,PRGESZ,init_table_size,f);
  fwrite("program",1,8,f);
  fwrite("\x4prog---",1,8,f);
  fwrite(&pip,sizeof(progInit),1,f);

}


#define writeError() error("error writing output file")

void mod_writeraw(FILE *f, SectionInfo* info)
{
  int wrote;
  enter(DBSUB,"mod::writeRaw");
  sign("writing %i bytes of pure data...",info->size);
  wrote=fwrite(info->data,1,info->size,f);
  sign("wrote %i/%i\n",wrote,info->size);
  leave();
}

void mod_writereloc(FILE *f,SectionInfo* info)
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
  summary *infos=NULL;
  unsigned int location;
  
  setmainframe();
  segv_setup();

  clpProcess(App.options,(clpArg){argc,argv});
  enter(DBMAIN,"main");
  init();
  App.inFile=_open(App.inName);
  if (location) sign("the program will be relocated at %x\n",location);
  else sign("no relocation needed\n");
  infos=_analyse(App.inFile);

  if (! infos->text) error("no .text section found !!");

  prgBuildHeader(infos);
  prgBuildPip(infos);

  /** warning! scnno is already decremented !*/
  sign("calculating new section offsets\n");
  if (infos->text) infos->sectionsBase[infos->text->scnno]=0;
  if (infos->data) infos->sectionsBase[infos->data->scnno]=pip.csize*4096;
  if (infos->bss)  infos->sectionsBase[infos->bss->scnno]=  
      ((infos->text?pageup(infos->text->size):0) + 
       (infos->data?pageup(infos->data->size):0))*4096;

  if (!infos->symbols) {
    sign("loading symbols table ...\n");
    infos->symbols=(SymTable*)
      _loadsymbols(App.inFile, infos, infos->sectionsBase, infos->nbSections);
  }

  /** this is because the file isn't linked. */
  if (infos->data) infos->data->base=0;
  if (infos->text) infos->text->base=0;

  // may resize the program-loading list.
  sign("building headers\n");
  if (infos->symbols) prgFindEntryPoint(infos);


  sign("relocating...\n");
  if (infos->text) _relocate(App.inFile,infos,infos->text,0);
  if (infos->data) _relocate(App.inFile,infos,infos->data,0);
  if (App.errors){
	fclose(App.outFile);
	remove(App.outName);
	fprintf(stderr,"%i pending errors...\n",App.errors);
	error("external references remaining");
  }

  // 'entry point' must be called _before_ this ;)
  prgBuildList(infos);

  sign("writing output file:\n");

  prgWriteHeader(App.outFile);


  if (infos->text) mod_writeraw(App.outFile,infos->text);
  if (infos->data) mod_writeraw(App.outFile,infos->data);

  fclose(App.outFile);
  
  leave();
  exit(0);

}
