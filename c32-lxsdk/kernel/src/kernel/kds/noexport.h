/****
 ** stuff shared within the "modules & KDS" component, but that should not
 ** be viewable from the other components.
 **--
 ** initial release : Pype @ 11.06.03 (-Wall milestone)
 ****/

#ifndef __KDS_NOEXPORT
#define __KDS_NOEXPORT

#ifdef __COMPONENT__
#define __COMPONENT__ KDS
#error "__component__ already defined"
#else
#define __COMPONENT__ KDS
#endif

#include <sys/kds.h>
#include <sys/domains.h>
#include <sys/kdsobj.h>
#include <file/kmod.h>

kdsNamer* kdsWrapObject(kdsNamer *holder, kdsObject obj);
char *kdsStdToString(kdsStdRecognizer *oracle, kdsObject  obj);
void kdsStdSetId(kdsStdRecognizer *me, kdsObject obj, int serial);

kStatus modExportOneSymbol(kdefSyms *def);
kStatus modRemoveOneSymbol(kdefSyms *def,kdsModule *referrer);
kStatus modCreateGroup(kdefSyms *def);
kStatus modImportOneSymbol(kdsModule *mod,kdefSyms *def);
void modTranslate(kdsModule *mod, dword* target);
kStatus modAutoImportOne(kdsModule *mod, kdefSyms *def);
kStatus modExportSymbols(kdsModule *mod, kdefSyms *def, kdefLoadingStage stg);
char **modCheckInterfaces(kdsService *svc,char **iname);
kStatus modRegisterOneClient(kdefClient *c);
char *modToString(kdsRecognizer*, kdsModule* mod);

#include <koLib/avlnode.h>
typedef struct rmod_object {
  struct avlNode pointers;
  kdsModule *mod;
} rmod_object;

int rmodCompare(void *rmod1, void *rmod2);
kStatus rmodAdd(kdsModule *mod);
kStatus rmodDel(kdsModule *mod);
kStatus rmodFindOwner(void *sym, kdsModule *requester);

kStatus modCheck(void *file);
void *modPlace(void *file, modType type);
kStatus modUnload(kdsModule *mod);
kStatus modUnlink(kdsModule *mod);
kStatus modLink(kdefModule *def, kdsModule *mod, modType type);

kdefService* modServiceLoad(kdefService *def);
kStatus modRegisterClients(kdsModule *mod,kdefClient *c,int locals);
kStatus modLoadServer(kdsModule *mod,kdefServer *s);

typedef struct kQueue* (queueCtor)();
void kdsAsyncServerLoop();
kStatus modAsyncServer(kdsModule *mod, kdefServer *srv);

kdsNamer *kdsNamerNew(struct kdsDomain*, kdsNamerFlags rights, int hintsize);
void kdsNamerKill(kdsNamer *n);

kStatus __kdsAddImplement(kdsInterface *itf,kdsImplement *imp);

void kdsFlushInterner(struct kdsDomain* dom);
dword kdsHash(char *name);
struct kdsBinding *kdsMakeBinding(char *name, dword value, kdsBindingFlag f, 
				  struct kdsBinding *tgt);
char *_nextToken(char *c);

extern kdsRecognizer kModRecognizer;

kStatus kdsCheckDomain(kdsNamer *namer);
kdsValue kdsRemoteLookup(kdsDomain *to, kdsNamer* target, char *path, byte *type);
char* kdsRemoteRlookup(kdsDomain *to, kdsNamer *target, char *path,  unsigned uid, byte *type);
void* _kds_alloc_tree(unsigned size);

kdsBinding *kdsMakeBinding(char *name, dword value, kdsBindingFlag f, 
			   kdsBinding *tgt);

extern kdsNamer* kdsModules;

#ifdef __DEBUG__
#define dump_def(x) _dump_def(x)
#define dump_mod(x) _dump_mod(x)
#else
#define dump_def(x)
#define dump_mod(x)
#endif


#endif

