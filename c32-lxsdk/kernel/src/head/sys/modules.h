#ifndef __MODULES_H
#define __MODULES_H
#include <sys/error.h>
#include <file/kmod.h>
enum modErrors {
  KERR_MODSTRUCT=KERR_MODUNKNOWN+1, //!< bad module structure.
  KERR_MODMTHD, //!< mauvaise méthode dans une interface existante.
  KERR_MODBASEITF, //!< interface à étendre inexistante.
  KERR_MODPOLICY, //!< politique de service introuvable.
  KERR_MODSVC,    //!< service introuvable.
  KERR_MODMAP,    //!< mise en mémoire du module impossible
  KERR_MODREG,    //!< module déjà enregistré.
  KERR_MODNOTEMPLATE, //!< impossible de trouver un modèle d'objet.
};

#define STR(x) KDS_ATOMIC|KDSA_ALPHA, {str: x}
#define INT(x) KDS_ATOMIC|KDSA_INT, {i: x}
#define PTR(x) KDS_ATOMIC|KDSA_POINTER, {ptr: &x}
#define SET KDS_SET

extern kdsNamer *kdsServices;
extern kdefService define_services[];
extern kdefSyms export_symbols[];
extern kdefServer export_servers[];
extern kdefClient define_clients[];
#endif
