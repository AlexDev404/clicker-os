#include "global.h"


int main(int argc, char* argv[])
{
  FILE *xa=fopen("/home/pype/.xemacs-action","w");
  if (!xa) fatal("opening xemacs-action");
  fprintf(xa,"(find-file \"%s\")\n",argv[1]);
  fclose(xa);
  fclose(fopen("/home/pype/.xemacs-flag","w"));
}
