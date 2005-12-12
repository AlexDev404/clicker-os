/******************** Clicker Kernel Making Tool  ***********************
 **  ELF to SFS converter                                              **
 **--------------------------------------------------------------------**
 ** Makes a .kof file (i.e. a kernel object file) out of a regular .o  **
 ** produced by Linux (i.e. a Executable & Linkable Format :)          **
 **                                                                    **
 ** usage: coff2sfs <inputfile> [-o <outputfile>]                      **
 ***********************************************************************/
#include <stdlib.h>
#define __NO_STD_TYPES__
#include "elf2sfs.h"

FILE *Output;

int elfCheckHeader(Elf32_Ehdr *h)
{
  int err=ER_OK;;

  enter(DBSUB,"elf::check Header");
  sign("header : [%ac]",sizeof(Elf32_Ehdr),h);
  if (strncmp(h->e_ident, ELFMAG,4)) err=ER_MAGIC;
  if (h->e_type!= ET_EXEC) err=ER_BADCLASS;
  if (h->e_machine != EM_386) err=ER_BADMACHINE;
  if (h->e_version != EV_CURRENT) err=ER_VERSION;
  leave();
  return err;
}


void elfCopySection(elfimage *img,
		     elfsection *c, 
		     FILE *out)
{
  void *buffer;
  int i;

  enter(DBSUB,"Copy ELF Section");

  sign("  %i",c->header.p_type);
  sign(" - at %x in file",c->header.p_offset);

  if(c->header.p_offset) {
    fseek(img->file,c->header.p_offset,SEEK_SET);
    sign(" - %i bytes wide",c->header.p_filesz);
    buffer=(void *)calloc(c->header.p_filesz,1);
    if(!buffer) fatal("memory");
    i=fread(buffer,1,c->header.p_filesz,img->file);
    sign("(r %i)",i);
    anykey();
    sign("\n%ac\n",c->header.p_filesz,buffer);
      

    i=fwrite(buffer,1,c->header.p_filesz,out);
    sign("(w %i)",i);
  }
  else sign("- NOLOAD");
  leave();
}

// loads an image of ELF file in memory
// you might find my section-loader weird, but hey,
// it only need 2*n operations instead of the n*(n-1)/2
// required by a "put-item-at-end-of-list" scheme ;-)
int elfLoad(elfimage *img)
{
  int errcode;
  int i;
  elfsection *all,*curr;

  enter(DBSUB,"load ELF");

  //---[1]- Load the FILE HEADER -----------------------------
  sign("* header... ");
  img->head=(Elf32_Ehdr*)calloc(sizeof(Elf32_Ehdr),1);
  fread(img->head,sizeof(Elf32_Ehdr),1,img->file);
  if (errcode=elfCheckHeader(img->head)) {
    sign("error #%i!",errcode);
    leave();
    return ER_WRONG_HEADER + errcode;
  }
  sign("ok.\n");

  //---[2]- Load optionnal header if exists ------------------
  /*  if(img->head->e_phoff) {
      sign("* optionnal header (prog)... ");
      img->prog=(Elf32_Phdr*)calloc(img->head->e_phnum,
      img->head->e_phentsize);
      fread(img->prog,img->head->e_phnum,img->head->e_phentsize,img->file);
      sign("ok.\n");
      }
      else img->prog=NULL;
  */
  //---[3]- Load all section headers in a linked list --------
  all=NULL;
  sign("* sections");
  fseek(img->file, img->head->e_phoff,SEEK_SET);
  for(i=img->head->e_phnum;i>0;i--) {
    sign(".");
    curr=(elfsection*)calloc(sizeof(elfsection),1);
    curr->next=all;
    fread(&(curr->header),img->head->e_phentsize,1,img->file);
    sign("curr->header = [%ac] (shesz=%i)\n",sizeof(curr->header),
	 &(curr->header),img->head->e_shentsize);
    anykey();
    all=curr;
  }
  img->sect=NULL;
  while(all) {
    curr=all; all=all->next;
    curr->next=img->sect;
    img->sect=curr;
  }
  sign("\n");
  leave();
  return 0;
}

int clpSetOutput(clpArg arg,int from)
{
  clpCheck(arg,from,1,"-o");
  /*  fclose(Output); */
  Output=fopen(*(arg.v+from+1),"w+b");
  if(!Output) fatal("opening output file");
  clpRemove(&arg,from,2);
  return arg.c-2;
}

clpSet clpElfMaker={
  "-",1,"ElfMaker General Options",
  {{"o",&clpSetOutput,"define output file"}
  },NULL
};
  
  
elfimage eimg;

struct sfsheader Header={
  SFS_KERNEL_MAGIC,
  0,0,0
};

main(int argc,char *argv[])
{

  elfsection *curr;
  clpArg arg={argc,argv};

  clpElfMaker.next=clpOptions;
  clpOptions=&clpElfMaker;
  Output=NULL;

  clpProcess(clpOptions,arg);
  if(!Output) Output=fopen("default.out","w+b");
  enter(DBMAIN,"main");
  anykey();
  if (arg.c<1){
    fprintf(stderr,"usage: %s <inputfile> <options>\n",argv[0]);
    fprintf(stderr,"try %s --help\n",argv[0]);
    exit(-1);
  }
  eimg.file=fopen(arg.v[1],"rb");
  if (!eimg.file){
    fprintf(stderr,"invalid input file %s\n",arg.v[1]);
    exit(-1);
  }
  sign("loading and checking headers\n");
  if (elfLoad(&eimg)) error("invalid ELF file");

  sign("calculating SFS header...\n");
  Header.entry=eimg.head->e_entry;
  for (curr=eimg.sect; curr; curr=curr->next) {
    Header.alloc+=curr->header.p_memsz;
    if(curr->header.p_offset) Header.lsize+=curr->header.p_filesz;
  }

  sign("writing\n");
  fwrite(&Header,sizeof(struct sfsheader),1,Output);
  sign("copying sections...\n");
  for (curr=eimg.sect; curr; curr=curr->next) 
    elfCopySection(&eimg,curr,Output);
  sign("done.\n");
  fclose(Output);
  fclose(eimg.file);
  leave();
  exit(0);
 
}
  
  
  
