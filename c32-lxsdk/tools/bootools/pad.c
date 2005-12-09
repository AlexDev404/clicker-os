#include <stdlib.h>
#include <stdio.h>




main(int argc, char* argv[])
{
  int bsize;
  int bno;
  char *pad;

  if (argc<=2) fprintf(stderr,"usage: pad <blocksize> <blockno>");
  
  bsize=atoi(argv[1]);
  bno=atoi(argv[2]);
  
  pad=calloc(bsize,1);

  while (bno) {
    fwrite(pad,bsize,1,stdout);
    bno--;
  }

  exit(0);
}
