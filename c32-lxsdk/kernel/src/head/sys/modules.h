#ifndef __MODULES_H
#define __MODULES_H
#include <sys/error.h>
#include <file/kmod.h>
//! identifies possible errors loading a module.
enum modErrors {
  KERR_MODSTRUCT=KERR_MODUNKNOWN+1, //!< bad module structure.
  KERR_MODMTHD, //!< bad method in an existing interface
  KERR_MODBASEITF, //!< cannot find the base interface to be extended
  KERR_MODPOLICY, //!< service policy cannot be resolved
  KERR_MODSVC,    //!< service cannot be found
  KERR_MODMAP,    //!< cannot map the module in memory
  KERR_MODREG,    //!< cannot register the module (duplicate load request ?)
  KERR_MODNOTEMPLATE, //!< object template (for queues, threads, etc) cannot be found.
  KERR_MODLOOPDEPENDS, //!< cyclic dependencies.
};


/* XXX: now, there are KINT, KSTR, KMKSET, etc. this should be deprecated.
 */
#define STR(x) KDS_ATOMIC|KDSA_ALPHA, {str: x}
#define INT(x) KDS_ATOMIC|KDSA_INT, {i: x}
#define PTR(x) KDS_ATOMIC|KDSA_POINTER, {ptr: &x}
#define SET KDS_SET

extern kdsNamer *kdsServices;
extern kdefService define_services[];
extern kdefSyms export_symbols[];
extern kdefServer export_servers[];
extern kdefClient define_clients[];

kStatus modLoad(char *name, kdsModule **target);
kStatus modRemove(char *modname);
kStatus modLoadList(char* listfile);

#endif
