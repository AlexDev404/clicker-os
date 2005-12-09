/************************************************************************
 ** KMOD infos                                                         **
 **--------------------------------------------------------------------**
 ** Dumps some informations about a KMOD file ...                      **
 ***********************************************************************/
#include <string.h>
#include "global.h"
//#include "debug.h"

#define AUTOSIZE 0
typedef ulong dword;
typedef ushort word;

#include <sys/naming.h>
#include <sys/kdsdef.h>

//#include "coff.h"
#include "modmaker.h"


extern clpSet clpDebug;
struct appParams App={ options:&clpDebug};

sfsHeader sfs;
modHeader mod;

char *modClasses[]={
  "kernal","system","intermediate","end-level"
};

kmod_open(char *name) {
  FILE *f;
  enter(DBFILE,"kmod::open");
  if (!(f=fopen(name,"r"))) error("cannot open input file");
  if (fread(&sfs,SFSHSZ,1,f)!=1) error("cannot read headers");
  if (fread(&mod,MODHSZ,1,f)!=1) error("cannot read headers");
  App.inFile=f;

}

sfs_analyse(sfsHeader *h)
{
  enter(DBFILE,"sfs::analyse");
  switch(h->magic) {
  case SFS_KERNEL_MAGIC:
    printf("Kernel Image ");
    break;
  case SFS_MODULE_MAGIC:
    printf("Kernel Module");
    break;
  case SFS_DSKIMG_MAGIC:
    printf("Disk Image   ");
    break;
  default:
    error("unrecognized SFS magic field");
  }
  printf("-- load=%x\talloc=%x\tentry=%x\n",
	 h->lsize,h->alloc,h->entry);
  leave();
}

kds_name(char *target, kdefSyms *symbol) {
  long addr=(long)symbol->value;
  struct kmodXReloc r;
  sign("symbol name @ %x, reloc list starts at %x\n",
       symbol->name, symbol->value);
  fseek(App.inFile,(long)symbol->name+mod.body+mod.bodysz-mod.runsize,SEEK_SET);
  fread(target,1,256,App.inFile);
  printf("%s ",target);
  if (addr) printf(":");
  while (addr) {
    fseek(App.inFile,addr+mod.body,SEEK_SET);
    fread(&r,sizeof(r),1,App.inFile);
    if (r.offset==-2048) printf(">%x ",addr);
    else printf("@%x (+%i) ",addr,r.offset);
    addr=r.next;
  }
}


kds_analyse() {
  static char *types="-@*#&%$--@*#&%$-";
  static char tree[256];
  char* tptr=tree;
  kdefModule kmd;
  enter(DBFILE,"kmod::kds_analyze");
  sign("moving to %x",sfs.entry+mod.body+mod.bodysz-mod.runsize);
  fseek(App.inFile,sfs.entry+mod.body+mod.bodysz-mod.runsize,SEEK_SET);
  if (fread(&kmd,sizeof(kmd),1,App.inFile)!=1) 
    error("cannot read LINK section");
  sign("[%ac]",sizeof(kmd),&kmd);
  printf("magic field %s\n",kmd.magic);
  if (strncmp(kmd.magic,MOD_LINK_MAGIC,sizeof(int)))
    error("bad magic for link session");
  
  printf("init function  @ %x\n",kmd.init);
  printf("reset function @ %x\n",kmd.reset);
  printf("autosyms list  @ %x\n",kmd.autosyms);

  if (kmd.autosyms) {
    static char name[256];
    long p=(long)(mod.body+((void*)kmd.autosyms)-mod.target+mod.bodysz-mod.runsize);
    kdefSyms s={type:KDSX_IMPORT};
    
    printf("symbols (from file offset %x):\n",p);


    while ((s.type&KDSX_COMMANDMASK)!=KDSX_END) {
      fseek(App.inFile,p,SEEK_SET);
      if (fread(&s,sizeof(s),1,App.inFile)!=1)
	error("cannot read entry");
      anykey();
      switch(s.type&KDSX_COMMANDMASK) {
      case KDSX_GROUP:
	printf(   "%s+-- |/_/ ",tree);
	kds_name(name,&s);
	printf("\n");
	strcpy(tptr,"|    ");
	tptr+=5;
	break;
      case KDSX_ENDGROUP:
	if (tptr-tree<0) error("unbalanced commands");
	printf("%s=\n",tree);
	tptr-=5;
	*tptr=0;
	break;
      case KDSX_SYMPORT:
	printf(   "%s+-- %c",tree,types[kdsExportType(s.type)],name);
	kds_name(name,&s);
	printf("\n");
	break;
      case KDSX_END:
	if (tptr-tree!=0) error("pending open groups");
	printf("-\n");
	break;
      default:
	printf("unknown command %i!\n",s.type);
	
      }      
      p+=sizeof(s);
    }
  }
  leave();
}



kmod_analyse() {
  enter(DBFILE,"kmod::analyse");
  sfs_analyse(&sfs);
  if (sfs.magic==SFS_MODULE_MAGIC) {
    printf("KMOD version %d.%d\n",mod.vermaj,mod.vermin);
    printf("name : %s\n",mod.name);
    if (mod.type > MOD_ENDLEVEL)
      error ("unrecognised module type");
    printf("type : %s module\n",modClasses[mod.type]);

    
    if (mod.vermaj<KMOD_VERSION_MAJOR || 
	(mod.vermaj==KMOD_VERSION_MAJOR && mod.vermin!=KMOD_VERSION_MINOR))
      error ("cannot map old modules");

    printf("------------- file map -------------\n");
    printf("%8x .. %8x : headers\n", 0,mod.body);
    printf("%8x .. %8x : body\n",mod.body,mod.body+mod.bodysz);
    printf("%8x .. %8x : link\n",mod.body+mod.bodysz,mod.body+sfs.lsize);
    printf("%8x .. %8x : reloc\n",mod.reloc,mod.reloc+4*mod.nbrelocs);
    printf("\n");

    printf("----------- process map ------------\n");
    printf("%08x .. %08x : body image\n",mod.target,mod.target+mod.bodysz);
    printf("%08x .. %08x : bss \n",mod.target+mod.bodysz,mod.target+mod.runsize);
    printf("%08x .. %08x : link (temporary)\n",mod.target+mod.runsize,
	   mod.target+sfs.lsize);
    printf("\n");

    if (mod.vermaj==KMOD_VERSION2_MAJOR) {
      printf("KDS2 module detected : \n");
      kds_analyse();
    }
    
  } else error("not a module !");
}

//--------------------------------------------------------------------
// Main routine
//--------------------------------------------------------------------
main(int argc, char *argv[])
{
  clpProcess(App.options,(clpArg){argc,argv});
  enter(DBMAIN,"main");
  App.inName=argv[1];
  kmod_open(App.inName);
  kmod_analyse();
  close(App.inFile);
  leave();
}
