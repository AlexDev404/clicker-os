#include <stdlib.h>
#include <stdio.h>
/* last debug: pype @ 14.1.4
 *   -- make sure files that are N*bsize are handled correctly
 */



main(int argc, char* argv[])
{
  int bsize;
  int bno;
  char *pad;

  if (argc<=1) fprintf(stderr,"usage: <source> | pad <blocksize> ");
  
  bsize=atoi(argv[1]);
  
  pad=calloc(bsize,1);

  while (!feof(stdin)) {
    memset(pad,0,bsize);
    if (fread(pad,1,bsize,stdin)!=0)
      fwrite(pad,bsize,1,stdout);
  }

  exit(0);
}
