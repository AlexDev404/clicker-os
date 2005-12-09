/***********
** Note: This file *MUST* be called KDS.C so that its declarations won't
** be active in slang when __KDS_H is defined.
** It is not compiled and is only used by SLANG compiler
**----------
************/
@plugin "symbols.pl"

symbols "kernel";

group "ksyms.kds"  {
  kdsError export("send") kdsSend(kdsService *svc, char *code, void *msg);
  kdsClient* export("addClient") kdsAddClient(kdsService *svc,
					      char *interface,char **names,
					      kdsProcPtr **tbl);
  void export("unregisterClient") kdsUnregisterClient(kdsClient *me);
  kdsError export("invoque") kdsInvoque(kdsClient *me, int no, void *m);
  void export("lock") kdsLock(kdsClient *me);
  void export("unlock") kdsUnlock(kdsClient *me);

  kStatus export("register") kdsRegister(kdsNamer *n, char *path, 
					 kdsBindingFlag f, kdsValue val);
  kStatus export("unregister") kdsUnregister(kdsNamer *n, char *path);
  kdsValue export("lookup") kdsLookup(kdsNamer *n, char *path, byte *type);
  char* export("rlookup") kdsRLookup(kdsNamer *n, char *path,int uid);
  kStatus export("update") kdsUpdate(kdsNamer *n, char *path, kdsValue val);
  kdsNamer* export("findpath") kdsFindPath(kdsNamer *from, char *path, 
					      char **terminal, int user);
     
  char* export("intern") kdsIntern(char *ext);
  char* export("validate") kdsValidate(char *i);
  void export("discard") kdsDiscard(char*i);
  void* export("doCheck") kdsDoCheck(char *path);
  kStatus export("refresh") kdsClientRefresh(kdsClient *me);
  kdsNamer* export("mkdir") kdsNamerNew(kdsDomain* dom, kdsNamerFlags rights, int hintsize);
}

