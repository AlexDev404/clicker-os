enum docType {DOC_END, DOC_COMPONENT, DOC_INTERFACE};

typedef struct docEntry {
  enum docType type;
  struct {
    char *name;
    char *descr;
    char *files;
    char *include;
    char *functions;
  } item;
} docEntry;

typedef struct docModule {
  char *name;
  char *infos;
  docEntry holds[0];
} docModule;

#ifndef __NO_SUBSTITUTION__
#define module(_name,_infos) docModule module={ .name= #_name, .infos=_infos, .holds = {
#define endm {.type=DOC_END}} };
#define def
#define fed 
#define api /##/
#define uses /##/
#define extends /##/
#define implements /##/
#define external /##/

#define component(_name) { .type=DOC_COMPONENT, \
       .item={ .name= #_name,
#define end }}, /##/

#define interface(_name) { .type=DOC_INTERFACE,\
       .item={ .name= #_name,

#endif
