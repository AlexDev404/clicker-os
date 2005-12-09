#include "global.h"
//#include "htmlImage.h"
#include "time.h"

#define out(m,args...) fprintf(outFile,m, ## args)

/* FolderId is a tiny filter that will take the output of a "ls -l"
   command and make an html table with the files he finds.
*/

FILE *outFile;

extern char *currFile;
char *direxclude[]={"html","latex","man","CVS"};
#define DIR_EXCL_NB 4	    
char *filexclude[]={"FOLDER.ID","doxygen-config","YES","rule.dep","rule.mak",
		    "rule.dpc","rule.mkc","kernel.dsk","kernel.prj"};
#define FILEXCL_NB 9
char *extexclude[]={".o",".mo",".kmd",".map",".sym",".d",".s",".e",NULL};

char* hasExtension(char *filename) 
{
  int i=0;
  char *c,*extension=NULL;
  for (c=filename;*c;c++)
    if (*c=='.') extension=c;
  return extension;
}

char *checkExecutable(FILE *f)
{
  char buffer[16];
  
  fread(buffer,1,4,f);
  buffer[4]=0;
  sign("%ac",6,buffer);
  return (strcmp(buffer+1,"ELF")?"<td>unknown format</td>":
	  "<td>ELF binary file</td>");
}


char *path;
char cvt_path[512];
char *prefix;
char outname[512];

main(int argc, char *argv[])
{
  char buffer[2048];
  time_t t;
  int recursive=0;
  
  dbInit();

  enter(DBMAIN,"main");
  if (argc>3 && !(strcmp(argv[3],"--recursive"))) {
    recursive=1;
    argc--;
  }
  if (argc>2) { 
    char *c;
    path=argv[2];
    strncpy(cvt_path,path,512);
    for (c=cvt_path;*c;c++)
      if (*c=='/') *c='-';
  } else error("usage: %s [prefix] [path] <--recursive>\a\n");
  
  if (argc>1) {
    prefix=argv[1];
  } else error("usage: %s [prefix] [path] <--recursive>\a\n");
  
  strcpy(outname,"/home/pype/.enlightenment/clicker/source-");
  strcat(outname,cvt_path);
  strcat(outname,".menu");

  sign("creating new file %s...\n",outname);
  outFile=fopen(outname,"w");
  if (!outFile) fatal("cannot open output file");
  out("\"C32: %s\"\n",path);
  sign("1\n");

  fflush(stdout);

  while (!feof(stdin)) {
    char *curr,*word,*prevword;

    memset(buffer,0,2048);
    fgets(buffer,2048,stdin);
    buffer[strlen(buffer)-1]=0;
    sign(".");

    for (curr=buffer,word=buffer;*curr && *(curr+1);curr++)
      if (*curr==' ' && *(curr+1)!=' ' && *(curr+1)!='\n') {
	prevword=word;
	word=curr+1;
      }

    sign("<%s|%s>\n",word,prevword);
    if (strlen(word) && (strcmp(word,(argc>2)?argv[2]:"FOLDER.ID")) &&
	word[strlen(word)-1]!='~' &&
	!(strlen(word)>2 && word[strlen(word)-2]=='.' && 
	  (word[strlen(word)-1]=='o' || word[strlen(word)-1]=='d'))) { 
      switch(buffer[0]) {
      case '-':{
	int i;
	char *ext;
	/* regular file */
	sign("file");	
	if (ext=hasExtension(word)) {
	  sign("checking extension (%s)",ext);
	  for (i=0;extexclude[i] && strcmp(ext,extexclude[i]);i++) sign("[%s]",extexclude[i]);
	  if (extexclude[i]) { 
	    sign("excluded by extension\n");
	    break;
	  }
	}
	for (i=0;i< FILEXCL_NB;i++)
	  if (!strcmp(word,filexclude[i])) break;
	if(i==FILEXCL_NB) {
	  sign("included.\n");
	  out("\"%s\" NULL exec \"xemacs-show %s/%s/%s\"\n",
	      word,prefix,path,word);
	}
      }
	break;
      case 'd':{
	int i;
	/* directory */
	sign("dir");
	sign("\n checking exclusion list...");
	for (i=0;i< DIR_EXCL_NB;i++)
	  if (!strcmp(word,direxclude[i])) break;
	if(i==DIR_EXCL_NB) {
	  sign("included.\n");
	  out("\"%s\" "
	      "\"/home/pype/.enlightenment/gnome_icons/gnome-folder.png\""
	      " menu \"clicker/source-%s-%s.menu\"\n"
	      ,word,cvt_path,word);
	  if (recursive) {
	    char command[512];
	    chdir(word);
	    snprintf(command,512,"ls -lX | %s \"%s\" \"%s/%s\" --recursive",
		     argv[0],prefix,path,word);
	    
	    sign("<%s>\n",command);
	    anykey();
	    system(command);
	    chdir("..");
	  }
	}
      }	  
      break;
      default:
	sign("unknown class");
	break;
      }
	
    }
    
  }
  leave();
  fclose(outFile);
  exit(0);
}
      
  
