#include <stdio.h>

int main(int argc, char* argv[])
{
  int i;
  char buffer [256];
  for (i=1;i<argc;i++) {
    sprintf(buffer,"make -C %s all",argv[i]);
    fprintf(stderr,buffer);
    system(buffer);
  }
}
