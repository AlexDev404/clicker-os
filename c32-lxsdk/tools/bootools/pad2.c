#include <stdlib.h>
#include <stdio.h>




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
    fread(pad,bsize,1,stdin);
    fwrite(pad,bsize,1,stdout);
  }

  exit(0);
}
