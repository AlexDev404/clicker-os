enum errors{
  E_NOERROR=0,
  E_ARGS,E_FOPEN,E_FILELENGHT,E_ARCH,
  E_SECTIONS,E_SYMBOLS
};
char *strerror[]={
  "no error",
  "usage: %s <inputfile> <outputfile>", // ARGS
  "input file (%s) not found",          // FOPEN
  "wrong format for input file %s",     // FILELENGTH
  "wrong architecture for input file %s", //ARCH
  "input should at least hold 2 sections", //SECTIONS
  "input should at least hold _entry symbol", //SYMBOLS

};
