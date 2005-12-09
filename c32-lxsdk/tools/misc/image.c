/******************** Clicker Kernel Making Tool  ***********************
 ** DiskImage writer                                                   **
 **--------------------------------------------------------------------**
 ** Makes a disk image out of a collection of file. The disk image just**
 ** regroup the datas of each file and puts a directory in the header. **
 **                                                                    **
 ** usage: image  <inputfiles> [-o <outputfile>]                       **
 **        default output file is "disk.img"                           **
 **--------------------------------------------------------------------**
 ** Last Change: Pype 04.02.01 : remove the 64K constraint             **
 **                   05.03.01 : automatically recognize KMOD files    **
 ***********************************************************************/

#include <stdlib.h>
#include <string.h>

#include "image.h"
#include "global.h"

FILE *Output;


int getClass(char *name) 
{
  if (strlen(name)>4 && !strncmp(name+strlen(name)-4,".kmd",4))
    return WORD('K','M','O','D');
  if (strlen(name)>4 && !strncmp(name+strlen(name)-4,".drv",4))
    return WORD('K','D','R','V');
  else return WORD('F','I','L','E');
}


char *getBaseName(char *name)
{
  char *c=name+strlen(name)-1;

  enter(DBSUB,"getBaseName");
  while (*c!='.' && *c!='/' && (int)c>(int)name)
    c--;
  sign("%s",c);
  if (c==name) {leave(); return name;}
  if (*c=='/') {leave(); return c+1; }
  *c=0;
  sign("--CUT--\n");
  c--;
  while (*c!='/' && (int)c>(int)name)
    c--;
  sign("%s",c);
  if (c==name) {leave(); return name;}
  else {leave(); return c+1;}
}

/* construit une image d'un fichier dont on donne le chemin d'accès. */
FileImage *readFile(char *name) 
{
  FILE *f;
  FileImage *fi;

  enter(DBSUB,"readFile");

  sign("* checking existence of %s.\n",name);
  if (f=fopen(name,"rb")) {
    fi=(FileImage*)calloc(1,sizeof(FileImage));
    fi->entry.class=getClass(name);
    strncpy(fi->entry.name,getBaseName(name),8);
    sign("* base name is %s\n",fi->entry.name);
    
    if (fseek(f,0,SEEK_END)) goto err;
    fi->entry.size=ftell(f);
    sign("* size is %x\n",fi->entry.size);
    fi->data=(char*)calloc(fi->entry.size,1);
    if (!fi->data) fatal("memory");
    fseek(f,0,SEEK_SET);
    sign("* reading datas\n");
    fread(fi->data,1,fi->entry.size,f);
    fclose(f);
    leave();
    return fi;
  }
  
 err:
  sign("invalid file %s: load cancelled\n",name);
  if (f) fclose(f);
  leave();
  return NULL;
}


int clpSetOutput(clpArg arg,int from)
{
  clpCheck(arg,from,1,"-o");
  /*  fclose(Output); */
  Output=fopen(*(arg.v+from+1),"wb");
  if(!Output) fatal("opening output file");
  clpRemove(&arg,from,2);
  return arg.c-2;
}

clpSet clpCoffMaker={
  "-",1,"CoffMaker General Options",
  {{"o",&clpSetOutput,"define output file"}
  },NULL
};

int main(int argc, char *argv[])
{
  int i;
  FileImage *fi;
  clpArg arg={argc,argv};
  SFSheader Header={DISK_MAGIC,0,0,sizeof(SFSheader)};
  SFSdirentry directory={WORD('D','I','R',0),".\0\0\0\0\0\0",sizeof(SFSheader),0};
  SFSdirentry end_of_dir={WORD('N','O','N','E'),"\0\0\0\0\0\0\0",0,0};
  FileImage *files=NULL;
  int NbFiles=0;
  int size=0;

  int pos=sizeof(SFSheader);

  clpCoffMaker.next=clpOptions;
  clpOptions=&clpCoffMaker;
  Output=NULL;

  arg.c=clpProcess(clpOptions,arg);
  if(!Output) {
	sign("using default output file \"disk.img\"");
	Output=fopen("disk.img","wb");
	anykey();
  }

  enter(DBMAIN,"main");
  sign("reading files...\n");
  for (i=1;i<arg.c;i++) {
    sign(".");
    if(fi=readFile(argv[i])) {
      fi->next=files;
      files=fi;
      NbFiles++;
      size+=fi->entry.size;
    }
  }
  sign("writing header...\n");
  Header.size=size+(NbFiles+2)*sizeof(SFSdirentry);
  directory.size=(NbFiles+2)*sizeof(SFSdirentry);
  Header.alloc=Header.size;
  Header.entry=0;
  
  fwrite(&Header,sizeof(SFSheader),1,Output);
  fwrite(&directory,sizeof(SFSdirentry),1,Output);
  pos=pos+(NbFiles+2)*sizeof(SFSdirentry);

  sign("writing root directory...\n");
  for(fi=files;fi;fi=fi->next) {
    FileImage *f;
    for(f=fi->next;f;f=f->next) 
      if (!strncmp(f->entry.name,fi->entry.name,8)) {
	fprintf(stderr,"the filename %s is not unique\a\n",fi->entry.name);
	exit(1);
      }
    fi->entry.pos=pos;
    fwrite(&(fi->entry),sizeof(SFSdirentry),1,Output);
    sign(".");
    pos+=fi->entry.size;
  }
  fwrite(&end_of_dir,sizeof(SFSdirentry),1,Output);
  if (pos>=65536) {
    fprintf(stderr,"Warning: the disk image is over 64Ko!\n");
    fprintf(stderr,"Ensure you're using SOS v0.2+ or you're about to have problems ;)\n");
  }
  sign("writing datas...\n");
  for(fi=files;fi;fi=fi->next) {
    fwrite(fi->data,1,fi->entry.size,Output);
    sign(".");
  }
  
  fclose(Output);
  leave();
  exit(0);
}
    
