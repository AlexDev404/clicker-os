#ifndef __API_SFS_H
#define __API_SFS_H

#include <file/sfs.h>

extern struct kdsClient *sys_filesClient;

enum sys_files_methods {SYS_FILES_OPEN=1,SYS_FILES_CLOSE,SYS_FILES_MAP,SYS_FILES_LIST};

static inline 
sfsFileImage *sfsOpen(char *fname,int *fullsize) {
  kfileMsg m={name:fname};
  if (kdsInvoque(sys_filesClient,SYS_FILES_OPEN,&m)==KDSE_OK) {
    if (fullsize) *fullsize = m.size;
    return (sfsFileImage*) m.mapped;
  } else return NULL;
}

static inline
void sfsClose(sfsFileImage* fi)
{
  kfileMsg m={mapped:fi};
  kdsInvoque(sys_filesClient,SYS_FILES_CLOSE,&m);
}

static inline 
void* sfsMap(char *name, int* fullsize)
{
  kfileMsg m={name:name};
  if (kdsInvoque(sys_filesClient,SYS_FILES_MAP,&m)==KDSE_OK) {
    if (fullsize) *fullsize = m.size;
    return m.mapped;
  } else return NULL;
}
  
#ifdef __SFS_HAS_LIST__
static inline
setcursor_object* sfsList()
{
  kfileMsg m={};
  if (kdsInvoque(sys_filesClient,SYS_FILES_LIST,&m)==KDSE_OK) {
    return (setcursor_object *)m.mapped;
  } else return NULL;
}
#endif
#endif
