#ifndef __MODULES_H
#define __MODULES_H
#include <sys/error.h>
#include <file/kmod.h>
enum modErrors {
  KERR_MODSTRUCT=KERR_MODUNKNOWN+1, //!< bad module structure.
  KERR_MODMTHD, //!< mauvaise m,Ai(Bthode dans une interface existante.
  KERR_MODBASEITF, //!< interface ,A`(B ,Ai(Btendre inexistante.
  KERR_MODPOLICY, //!< politique de service introuvable.
  KERR_MODSVC,    //!< service introuvable.
  KERR_MODMAP,    //!< mise en m,Ai(Bmoire du module impossible
  KERR_MODREG,    //!< module d,Ai(Bj,A`(B enregistr,Ai(B.
  KERR_MODNOTEMPLATE, //!< impossible de trouver un mod,Ah(Ble d'objet.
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
