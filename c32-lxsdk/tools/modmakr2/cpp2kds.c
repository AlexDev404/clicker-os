/********************************************************
 ** Converts C++ names into KDS names.                 **
 **----------------------------------------------------**
 ** <base>__<depth>(<len><namespace)*<type>            **
 ** <depth>::= $nil$ | Q$digit$ | Q_$digit$($digit$)+_ **
 ** i.e. lookup__Q25ksyms3kds<type>                    **
 ** Watch out: the path is straight encoded: only the  **
 **   last item of it is put at the front.             **
 ** We will use $ as a replacement of - inside of the  **
 ** name, but a leading $ is skipped.                  ** 
 ********************************************************/
#include <stdlib.h>
#include <string.h>
#define AUTOSIZE 0
#include "global.h"
#include "list.h"
#include <sys/kdsdef.h>
#include "modmaker.h"


#define MAX_PATH_LEN 256
#define MAX_SYM_LEN 256
#define DBSTRINGS 128

char symbol[MAX_SYM_LEN];
char* path[MAX_PATH_LEN];


nstree nsroot={"kds://"};

//! number of entries detected for the whole table
int nsentries=0;
//! number of bytes needed for the names.
int tank_size=0;

//! current position within the tank.
int tank_offset;
//! symbols tank
/*! Here will be copied all the strings that make symbols name, so that
 *  1) we know their future address within the ".link" section
 *  2) we can copy/paste all of them at once into the section.
 *  The size needed for the whole tank is defined by tank_size.
 */
char *tank;


/** install a name within the namespace tree.
 *  we directly use PATH to get the name.
 */
void nsInsert(nstree* parent, int lvl, SymTable *symbol)
{
  nstree *t;
  if (lvl) {
    for (t=parent->subs;t && strcmp(t->name,path[lvl]);
	 t=t->next);
    if (!t) {
      sign("building a new sub-space [%s]",path[lvl]);
      t=calloc(1,sizeof(nstree));
      *t=(nstree){name:path[lvl],next:parent->subs};
      nsentries+=2;
      tank_size+=strlen(t->name)+1;
      parent->subs=t;
    }
    nsInsert(t,lvl-1,symbol);
  } else {
    koList *lp;
    for (lp=parent->symbols; lp; lp=lCdr(lp)) {
      koList *ll=(koList*)lCar(lp);
      char *n=(char*)lCar(ll);
      if (!strcmp(n,path[0])) break;
    }

    if (lp==NULL) {
	sign("adding %s\n",path[0]);
	parent->symbols=lCons((ulong)lCons((ulong)path[0],(koList*)symbol),
				parent->symbols);
	nsentries++; //! always pairs GROUP/ENDGROUP :)
	tank_size+=strlen(path[0])+1;
    }
  }
}


//! Walks the NameSpace tree and produces information for auto-imports.
/*! For each symbol, we have to write a "kdefSymbol" entry in the table
 *  and copy the name in the 'tank' for Link section.
 *  Note that links to names in the the table should be correctly located,
 *  and so should be links to names. Therefore, we need .link section info.
 */
kdefSyms* nsWalk(nstree* t, kdefSyms *writeTo, ulong offset)
{
  koList *syms;
  char *replace;
  if (!t) return writeTo;

  *(writeTo++)=(kdefSyms){KDSX_GROUP, (void*)offset + tank_offset};
  for(replace=t->name;*replace;replace++) 
    if (*replace=='$') *replace='-';

  strcpy(tank+tank_offset,t->name);
  tank_offset+=strlen(t->name)+1;
  sign("<%s:",t->name);
  for (syms=t->symbols;syms;syms=lCdr(syms)) {
    koList *__sym=(koList*) lCar(syms);
    char *name=(char*)lCar(__sym);
    SymTable *symbol=(SymTable*) lCdr(__sym);
    sign("%s ",name);
    *(writeTo++)=(kdefSyms){KDSX_SYMPORT, (void*)offset + tank_offset, (void*)symbol->relocs};
    for(replace=name;*replace;replace++) 
      if (*replace=='$') *replace='-';
    strcpy(tank+tank_offset,name);
    tank_offset+=strlen(name)+1;
  }

  writeTo=nsWalk(t->subs,writeTo, offset);
  *(writeTo++)=(kdefSyms){KDSX_ENDGROUP};
  sign(">");
  return nsWalk(t->next,writeTo, offset);
}


//! prepares the tank and i/e list according to precalculated parameters.
/*! oh, well, for the same price, let's walk the tree, etc.
 *  just returns the address of the automatic imports.
 */
ulong nsProcess(SectionInfo *link, summary *sum) 
{  
  void *data;
  ulong entry;
  kdefSyms* walked;

  if (tank_size!=0 || nsentries!=0) {
    data=calloc(1,link->size + tank_size + (nsentries+1)*sizeof(kdefSyms));
    memcpy(data,link->data, link->size);
    entry = link->size;
    walked=(void*)(data + link->size);
    tank=(char*)(data + link->size + (nsentries+1)*sizeof(kdefSyms));
    *((kdefSyms*)nsWalk(nsroot.subs,walked,
			link->base+link->size + (nsentries+1)*sizeof(kdefSyms)))
      =(kdefSyms){KDSX_END};
    
    link->data=data;
    
    ((kdefModule*)(link->data + (sum->entry-link->base)))->autosyms=
      (void*)link->size+link->base+App.target;
    link->relocs=lCons(sum->entry + 7*sizeof(ulong), link->relocs);
    link->nbreloc++;
    link->size+=(tank_size + (nsentries+1)*sizeof(kdefSyms));
    
    
    return entry;
  } else return 0;
}



//! extracts the depth of the namespace path
char *ComputeDepth(char* input, int* depth) {
  if (*input!='Q') {
    *depth=1;
    return input;
  }
  if (*input=='Q' && *(input+1)!='_') {
    *depth=*(input+1)-'0';
    return input+2;
  } 
  *depth=atoi(input+2);
  return strchr(input+3,'_')+1;
}


/*! better suited to __<depth>(<size><namespace-path-item>)*$<name>)
 */
kStatus extern_convert(char *name, SymTable *symbol)
{
  int depth,i,len;
  char *trail;
  enter(DBSTRINGS,"C++(extern) -> KDS converter");
  
  for(trail=name;*trail=='_'; trail++);
  trail=ComputeDepth(trail,&depth);

  if (depth>=MAX_PATH_LEN) goto fail;
  for (i=0;i<depth;i++) {
    len=atoi(trail);
    if (len) {
      while (isdigit(*trail)) trail++;
      path[depth-i]=strncpy(calloc(len+1,1),trail,len);
      if (len==0 || strlen(path[depth-i])!=len) {
	fprintf(stderr,"name too long [%s](truncated by input reader):\n",name);
	App.errors++;
      }
      trail+=len;
    }/*  else { */
/*       fprintf(stderr,"name [%s] doesn't fit KDS requirements\n",name); */
/*       App.errors++; */
/*     } */
  }

  if (*trail!='$') goto fail;
  trail++;
  path[0]=strcpy(calloc(strlen(trail)+1,1),trail);
  
  nsInsert(&nsroot,depth, symbol);
  return intleave(SUCCESS);

 fail:
  {
    fprintf(stderr,"invalid format for external name [%s]\n",name);
    App.errors++;
    return intleave(FAIL);
  }
}



//! translates a C++ name into a KDS name in the path.
/*! we'll have a reversed list in PATH : symname at 0, "ksyms" or "koLib" at N
 *  this function is suited for the "function" mangled style
 *  "_name__<depth>(<size><namespace-path-item>)*".
 * \see extern_convert
 */
kStatus convert(char *name, SymTable* symbol)
{
  char *trail, *tmp,*recover=NULL;
  int depth,i;
  enter(DBSTRINGS,"C++ -> KDS converter");
  
  sign("looking for the base symbol name");
  if (App.dosSymbols) name++;
  
  if (!App.dosSymbols && (trail=strchr(name,'.'))) {
    sign("detected Linux-encoded _<base>.<name> format\n");
    *trail=0;
    recover=trail;
    path[0]=strcpy(calloc(strlen(trail+1)+1,1),trail+1);
    trail=name+1;
  } else {
    
    for (trail=name;trail && (tmp=strstr(trail,"__")); trail=tmp?tmp+2:NULL) 
      sign(".");
    if (!trail) goto fail;
    if (trail==name) return extern_convert(name,symbol);
    path[0]=strncpy(calloc(trail-name-1,1),name,trail-name-2);
  }
  sign("basename [%s], trail is %s\n",path[0],trail);
  trail=ComputeDepth(trail,&depth);
  sign("depth = %i, trail = [%s]\n",depth,trail);
  if (depth>=MAX_PATH_LEN) goto fail;
  for (i=0;i<depth;i++) {
    int len=atoi(trail);
    while (isdigit(*trail)) trail++;
    path[depth-i]=strncpy(calloc(len+1,1),trail,len);
    if (len==0 || strlen(path[depth-i])!=len) {
      fprintf(stderr,"name too long [%s](truncated by input reader):\n",name);
      App.errors++;
    }
    trail+=len;
  }
  
  nsInsert(&nsroot,depth, symbol);
  if (recover) *recover='.';
  return intleave(SUCCESS);
  
 fail:
  {
    if (recover) *recover='.';
    fprintf(stderr,"invalid format for external name [%s]\n",name);
    App.errors++;
    return intleave(FAIL);
  }
}
