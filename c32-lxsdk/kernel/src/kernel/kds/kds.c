/* -- slang -- */
/***********
** Note: This file *MUST* be called KDS.C so that its declarations won't
** be active in slang when __KDS_H is defined.
** It is not compiled and is only used by SLANG compiler
**----------
************/
#include <slang.h>

symbols
group("ksyms.kds")
     export("send") kdsError kdsSend(kdsService *svc, char *code, void *msg);
     export("addClient") kdsClient *kdsAddClient(kdsService *svc,
						 char *interface,char **names,
						 kdsProcPtr **tbl);
     export("unregisterClient") void kdsUnregisterClient(kdsClient *me);
     export("invoque") kdsError kdsInvoque(kdsClient *me, int no, void *m);
     export("lock") void kdsLock(kdsClient *me);
     export("unlock") void kdsUnlock(kdsClient *me);

     export("register") kStatus kdsRegister(kdsNamer *n, char *path, 
					    kdsBindingFlag f, kdsValue val);
     export("unregister") kStatus kdsUnregister(kdsNamer *n, char *path);
     export("lookup") kdsValue kdsLookup(kdsNamer *n, char *path, byte *type);
     export("rlookup") char *kdsRLookup(kdsNamer *n, char *path,int uid);
     export("update") kStatus kdsUpdate(kdsNamer *n, char *path, kdsValue val);
     export("findpath") kdsNamer* kdsFindPath(kdsNamer *from, char *path, 
					      char **terminal, int user);
     
     export("intern") char *kdsIntern(char *ext);
     export("validate") char* kdsValidate(char *i);
     export("discard") void kdsDiscard(char*i);
     export("doCheck") void *kdsDoCheck(char *path);
end
end

