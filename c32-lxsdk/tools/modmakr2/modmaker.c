/************************************************************************
 ** the ModMaker                                                       **
 **--------------------------------------------------------------------**
 ** Produces a Clicker module out of a "special" DjGpp COFF file       **
 ** Last Changes : pype - 28.06.01 - check synchronous/asynchronous    **
 ***********************************************************************/

#include "global.h"
#define AUTOSIZE 0
#include "coff.h"
#include "modmaker.h"
#include "kdsdef.h"

#ifndef __KDSDEF_H

typedef struct kdefServer {
    char *server_name;
    char *service_name;
  void *private;        //!< private datas
  int (*open)();
  int (*close)();
  int (*respawn)();
  void *wk;
  void *slp;
  void *imps; //!< all the implementations
  /*!< it must be ended by a "empty implementation" (one with the
   *   symbolic name being NULL and having 0 methods)
   */
  char *queue_name;
  void **queue_target;
  char *thread_name;
  void **thread_target;
} kdefServer;

#endif

#define writeError() error("error writing output file")

mod_check_servers(coffSectionInfo *link,int synchronous)
{
  kdefModule *mod;
  kdefServer *srv;
  enter(DBSUB,"mod::check_servers");
/*
  mod=(kdefModule*)link->data;
  sign("retrieving server from link datas @%x\n",link->data);
  srv=(kdefServer*)(link->data+(int)(mod->srv));
  sign("servers starting at %x\n",srv);
  for (;srv->server_name;srv++) {
    sign("server=[%ax]\n",sizeof(kdefServer)>>2,srv);
    anykey();
    sign("%s:",srv->server_name+(int)(link->data));
    anykey();
    if (synchronous && (srv->queue_name || srv->thread_name)) {
      fprintf(stderr,"asynchronous server %s in synchronous module.\n",
	      srv->server_name);
      error("module inconsistency");
    }
    if (!synchronous && ((srv->queue_name?1:0) ^ (srv->thread_name?1:0))) {
      fprintf(stderr,"hybrid server %s in asynchronous module.\n");
      App.errors++;
    }
  }
*/
  leave();
}

void mod_check(coffsummary *info)
{
  enter(DBSUB,"mod::check");
  if (!info->text || !info->data || !info->link || !info->bss) 
    error("section missing!");
  switch(App.type) {
  case MOD_KERNAL:
    sign("checking kernal module\n");
    mod_check_servers(info->link,1);
    break;
  case MOD_SYSTEM:
    sign("checking system module\n");
    mod_check_servers(info->link,0);
    break;
  default:
    error("unknown type: impossible to check!\n");

  }
  leave();
}

void mod_writeheaders(FILE *f,coffsummary *info,modType type)
{
  sfsHeader h={magic:SFS_MODULE_MAGIC};
  modHeader h2={vermaj:KMOD_VERSION_MAJOR,
		vermin:KMOD_VERSION_MINOR,
		type:type};
  enter(DBFILE,"mod::writeheaders");
  

  h.lsize=info->text->size+info->data->size+info->link->size;
#ifdef __MOD_V1_1__
  h.alloc=h.lsize;
  if ((info->bss->size)>(info->link->size))
    h.alloc+=(info->bss->size-info->link->size);
#else 
  h.alloc=h.lsize+info->bss->size;
#endif
  h.entry=info->entry;
  sign("SFS header : KMOD - load %x, alloc %x, run %x\n",
       h.lsize, h.alloc, h.entry);
  if (fwrite(&h,SFSHSZ,1,f)!=1) writeError();
  sign("building up module header...\n");
  strncpy(h2.name,App.name,16);
  sign("name copied\n");
  h2.target=App.target;
  h2.runsize=info->text->size+info->data->size+info->bss->size;
  h2.body=SFSHSZ+MODHSZ;
  h2.reloc=SFSHSZ+MODHSZ+h.lsize;
  h2.bodysz=h.lsize-info->link->size;
  h2.nbrelocs=(info->data->nbreloc + info->text->nbreloc +
	       info->link->nbreloc);
  sign("parameters set\n");
  sign("writing...");
  if (fwrite(&h2,MODHSZ,1,f)!=1) writeError();
  sign("ok\n");
  leave();
}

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
  coffsummary *infos;

  unsigned int location;
  clpProcess(App.options,(clpArg){argc,argv});
  enter(DBMAIN,"main");
  init();
  App.inFile=coff_open(App.inName);
  if (location) sign("the program will be relocated at %x\n",location);
  else sign("no relocation needed\n");
  infos=coff_analyse(App.inFile);

  mod_check(infos);

  sign("relocating...\n");
  coff_relocate(App.inFile,infos,infos->text,App.target);
  coff_relocate(App.inFile,infos,infos->data,App.target);

  //! let's do everything magical :)
  if (App.autoImported) 
    infos->autoimport=nsProcess(infos->link,infos)+infos->link->base;


  coff_relocate(App.inFile,infos,infos->link,App.target);

  if (App.errors){
	fclose(App.outFile);
	remove(App.outName);
	fprintf(stderr,"%i pending errors...\n",App.errors);
	error("external references remaining");
  }

  fprintf(stderr,"producing a type #%i module:\n",App.type);
  mod_writeheaders(App.outFile,infos,App.type);

  mod_writeraw(App.outFile,infos->text);
  mod_writeraw(App.outFile,infos->data);
  mod_writeraw(App.outFile,infos->link);
 
  mod_writereloc(App.outFile,infos->text);
  mod_writereloc(App.outFile,infos->data);
  mod_writereloc(App.outFile,infos->link);

  fclose(App.outFile);
  
  leave();
  exit(0);

}
