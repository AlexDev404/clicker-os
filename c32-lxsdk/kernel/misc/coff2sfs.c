/******************** Clicker Kernel Making Tool  ***********************
 ** COFF to SFS converter                                              **
 **--------------------------------------------------------------------**
 ** Makes a .kof file (i.e. a kernel object file) out of a regular .o  **
 ** produced by DjGpp (i.e. a Common Object File Format ;)             **
 **                                                                    **
 ** usage: coff2sfs <inputfile> [-o <outputfile>]                      **
 ***********************************************************************/

#include "coff2sfs.h"

FILE *Output;

int coffCheckHeader(FILHDR *h)
{
  if(h->f_magic!=I386MAGIC) return ER_MAGIC;
  if(!h->f_nscns) return ER_NO_SECTIONS;
  if((h->f_flags & 0xFEF0)) return ER_UNKNOWN_FLAGS;
  return ER_OK;
}

int coffCheckOptionnal(AOUTHDR *h)
{
  if(h->magic!=ZMAGIC) return ER_MAGIC;
  return ER_OK;
}

void coffCopySection(coffimage *img,coffsection *c, FILE *out)
{
  void *buffer;
  int i;

  enter(DBSUB,"Copy COFF Section");

  sign("  %s",c->header.s_name);
  sign(" - at %x in file",c->header.s_scnptr);

  if(c->header.s_scnptr) {
    fseek(img->file,c->header.s_scnptr,SEEK_SET);
    sign(" - %i bytes wide",c->header.s_size);
    buffer=(void *)calloc(c->header.s_size,1);
    if(!buffer) fatal("memory");
    i=fread(buffer,1,c->header.s_size,img->file);
    sign("(r %i)",i);
    
    sign("\n%ac\n",c->header.s_size,buffer);
      

    i=fwrite(buffer,1,c->header.s_size,out);
    sign("(w %i)",i);
  }
  else sign("- NOLOAD");
  leave();
}

// loads an image of COFF file in memory
// you might find my section-loader weird, but hey,
// it only need 2*n operations instead of the n*(n-1)/2
// required by a "put-item-at-end-of-list" scheme ;-)
int coffLoad(coffimage *img)
{
  int errcode;
  int i;
  coffsection *all,*curr;

  enter(DBSUB,"load COFF");
  //---[1]- Load the FILE HEADER -----------------------------
  sign("* header... ");
  img->head=(FILHDR*)calloc(FILHSZ,1);
  fread(img->head,FILHSZ,1,img->file);
  if (errcode=coffCheckHeader(img->head)) {
    sign("error #%i!",errcode);
    leave();
    return ER_WRONG_HEADER + errcode;
  }
  sign("ok.\n");
  //---[2]- Load optionnal header if exists ------------------
  if(img->head->f_opthdr) {
    sign("* optionnal header... ");
    img->aout=(AOUTHDR*)calloc(1,img->head->f_opthdr);
    fread(img->aout,1,img->head->f_opthdr,img->file);
    if (errcode=coffCheckOptionnal(img->aout)) {
      sign("error #%i!",errcode);
      leave();
      return ER_WRONG_OPTHDR + errcode;
    }
    sign("ok.\n");
  }
  else img->aout=NULL;
  //---[3]- Load all section headers in a linked list --------
  all=NULL;
  sign("* sections");
  for(i=img->head->f_nscns;i>0;i--) {
    sign(".");
    curr=(coffsection*)calloc(sizeof(coffsection),1);
    curr->next=all;
    fread(&(curr->header),SCNHSZ,1,img->file);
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

clpSet clpCoffMaker={
  "-",1,"CoffMaker General Options",
  {{"o",&clpSetOutput,"define output file"}
  },NULL
};
  
  
coffimage cimg;

struct sfsheader Header={
  SFS_KERNEL_MAGIC,
  0,0,0
};

main(int argc,char *argv[])
{

  coffsection *curr;
  clpArg arg={argc,argv};

  clpCoffMaker.next=clpOptions;
  clpOptions=&clpCoffMaker;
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
  cimg.file=fopen(arg.v[1],"rb");
  if (!cimg.file){
    fprintf(stderr,"invalid input file %s\n",arg.v[1]);
    exit(-1);
  }
  sign("loading and checking headers\n");
  if (coffLoad(&cimg)) error("invalid COFF file");

  sign("calculating SFS header...\n");
  Header.entry=(cimg.aout)?cimg.aout->entry:0;
  for (curr=cimg.sect; curr; curr=curr->next) {
    Header.alloc+=curr->header.s_size;
    if(curr->header.s_scnptr) Header.lsize+=curr->header.s_size;
  }

  sign("writing\n");
  fwrite(&Header,sizeof(struct sfsheader),1,Output);
  sign("copying sections...\n");
  for (curr=cimg.sect; curr; curr=curr->next) 
    coffCopySection(&cimg,curr,Output);
  sign("done.\n");
  fclose(Output);
  fclose(cimg.file);
  leave();
  exit(0);
 
}
  
  
  
