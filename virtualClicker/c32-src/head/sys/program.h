/******************************************************
 ** Structure of a user-program file                 **
 ******************************************************/

//! structure of the program header.
/*! this structure should be located at offset 0 of the file.
 */
typedef struct prog_header {
  kid32 magic;
  kversion version;
  int options;
} prog_header;
