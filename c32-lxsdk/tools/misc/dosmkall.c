#include <stdlib.h>
#include <stdio.h>

int main(int argc, char* argv[])
{
  int i;
  char buffer [256];
  if (argc<2) fprintf(stderr,"usage : %s [command] [subdirs ...]",
			argv[0]);
  for (i=2;i<argc;i++) {
    sprintf(buffer,"make -C %s %s",argv[i],argv[1]);
    fprintf(stderr,"%s\n",buffer);
    system(buffer);
  }
  exit(0);
}
