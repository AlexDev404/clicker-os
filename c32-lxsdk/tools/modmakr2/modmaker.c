/************************************************************************
 ** the ModMaker                                                       **
 **--------------------------------------------------------------------**
 ** Produces a Clicker module out of a "special" DjGpp  file           **
 ** Last Changes : pype - 28.06.01 - check synchronous/asynchronous    **
 ** Last Debug : pype - 27.04.03 - using "rb" for reading  KEXTs       **
 ***********************************************************************/

#include "global.h"
#define AUTOSIZE 0

#include <sys/kdsdef.h>
#include <file/kmod.h>
#include "modmaker.h"


mod_check_servers(SectionInfo *link,int synchronous)
{
  kdefModule *mod;
  kdefServer *srv;
  enter(DBSUB,"mod::check_servers");
#ifdef __CHECK_ASYNCHRNONOUS__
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
#endif
  leave();
}

void mod_check(summary *info)
{
  int i;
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
  for (i=0;i<App.xheaders_cnt;i++) {
    FILE* f;
    if (App.xheaders[i].mandatory&2) {
      int size=strlen(App.xheaders[i].file)+1;
      App.xheaders[i].size=size;
      App.xheaders_size+=8+size;
    } else {
      if (f=fopen(App.xheaders[i].file,"rb")) {
	int size;
	fseek(f,0,SEEK_END);
	size=(int)ftell(f);
	App.xheaders[i].size=size;
	App.xheaders_size+=8+size;
	sign("successfully identified %s (%i bytes) as data file for KEXT %i\n",
	     App.xheaders[i].file,App.xheaders[i].size, i);
	fclose(f);
      } else {
    	sign("bad KEXT %i (%s)\n",i,App.xheaders[i].file);
    	App.xheaders[i].size=-1; // mark as a bad kext.
      }
      anykey();
    }
  }
  sign("detected %i bytes in %i extra headers",App.xheaders_size,App.xheaders_cnt);
  leave();
}

void mod_writeheaders(FILE *f,summary *info,modType type)
{
  sfsHeader h={magic:SFS_MODULE_MAGIC};
  modHeader h2={vermaj:App.autoImported?KMOD_VERSION2_MAJOR:KMOD_VERSION_MAJOR,
		vermin:App.autoImported?KMOD_VERSION2_MINOR:KMOD_VERSION_MINOR,
		type:type};
  int i;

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
  h2.body=SFSHSZ+MODHSZ+App.xheaders_size;
  h2.reloc=SFSHSZ+MODHSZ+h.lsize+App.xheaders_size;
  h2.bodysz=h.lsize-info->link->size;
  h2.nbrelocs=(info->data->nbreloc + info->text->nbreloc +
	       info->link->nbreloc);
  sign("parameters set\n");
  sign("writing...");
  if (fwrite(&h2,MODHSZ,1,f)!=1) writeError();
  sign("ok\n");
  
  for (i=0;i<App.xheaders_cnt;i++) {
    struct kmodExtension kext={0,0,{}};
    int ksize=App.xheaders[i].size;

    memcpy(&(kext.magic),App.xheaders[i].tag,4);
    kext.size=ksize|(App.xheaders[i].mandatory&1?KMOD_MANDATORY_EXTENSION:0);
    if (ksize==0) fprintf(stderr,"WARNING: extension %s has null size\n",
			      App.xheaders[i].tag);
    // there is no point opening the file if the extension's size is 0.
    sign("writing KEXT#%i (%s, %i bytes)\n",
    	i, App.xheaders[i].file, App.xheaders[i].size);
    if (ksize!=-1 && fwrite(&kext,sizeof(kext),1,f)==1 && ksize!=0) {
      char data[ksize];
      int rbytes;

      if (!(App.xheaders[i].mandatory&2)) {
	FILE* source=fopen(App.xheaders[i].file,"rb");
	if (!source || (rbytes=fread(data,1,ksize,source))!=ksize) {
	  sign("only %i bytes can be read!\n",rbytes);
	  readError();    	
	} 
	if (fwrite(data,1,ksize,f)!=ksize) writeError();
	fclose(source);
      } else {
	if (fwrite(App.xheaders[i].file,1,ksize,f)!=ksize) writeError();
      }
    }
  }
  leave();
}

void mod_writeraw(FILE *f,SectionInfo* info)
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
// usage: mk <input file> <output file> <initial position>
//--------------------------------------------------------------------
main(int argc, char *argv[])
{
  summary *infos;

  unsigned int location;
  clpProcess(App.options,(clpArg){argc,argv});
  enter(DBMAIN,"main");
  init();
  App.inFile=(FILE*)_open(App.inName);
  if (location) sign("the program will be relocated at %x\n",location);
  else sign("no relocation needed\n");
  infos=(summary*)_analyse(App.inFile);

  mod_check(infos);

  sign("relocating...\n");
  _relocate(App.inFile,infos,infos->text,App.target);
  _relocate(App.inFile,infos,infos->data,App.target);

  //! let's do everything magical :)
  if (App.autoImported) 
    infos->autoimport=nsProcess(infos->link,infos)+infos->link->base;


  _relocate(App.inFile,infos,infos->link,App.target);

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
#ifdef __ENFORCE_RELOCS_ALIGNMENT__ 
  mod_align(App.outFile);
#endif
  mod_writereloc(App.outFile,infos->text);
  mod_writereloc(App.outFile,infos->data);
  mod_writereloc(App.outFile,infos->link);

  fclose(App.outFile);
  
  leave();
  exit(0);

}
