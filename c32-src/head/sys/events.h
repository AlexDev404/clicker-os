#ifndef __EVENTS_H
#define __EVENTS_H

#include <koLib/avlnode.h>

typedef enum eId{
  EID_TYPEMASK  =0x80000000, //!< reconnaître le type d'évènement:
  EID_SYSTEM    =0,          //!< évènement défini par le système
  EID_CUSTOM    =0x80000000, //!< évènement défini par un thread.

  EIDW_CLASSMASK=0x70000000, //!< classe d'évènement
  EIDW_IDMASK   =0x00ffffff, //!< identificateur (16 Mevents)

  EIDC_TSSMASK  =0x1fff0000, //!< thread responsable.
  EIDC_IDMASK   =0x0000ffff, //!< identificateur local.
  EIDC_PRIORITY =0x60000000, //!< priorité.

  EID_PRIORITYMASK=0xf0000000, //!< bits de priorité de l'évènement.
}eId;

#define eCUSTOM(tss,id) EID_CUSTOM|((tss<<13)&EIDC_TSSMASK)|(EIDC_IDMASK&id)
#define eSYSTEM(class,id) EID_WELLKNOWN|((class<<24)&EIDW_CLASSMASK)|(id&EIDW_IDMASK)

enum eFlags {
  EF_NORMAL=0, //!< évènement traité par le programme utilisateur
  EF_KERNEL=1, //!< évènement destiné au système.
};

typedef void (eFunction)(eId);

//! informations retenues à propos d'un évènement enregistré.
/*! Ces informations forment un ensemble repéré depuis le processus et 
 *  situées dans l'espace privé du processus. Elles servent au décodage par
 *  ePreprocess
 */
typedef struct eDefinition{
  struct avlNode pointers;
  eId id;  //!< identificateur de l'évènement.
  word tss; //!< thread responsable.
  byte flags; //!< paramètres supplémentaires.
  byte class;
  farptr handler; //!< position de branchement.
} eDefinition;

//! une entrée dans la liste e_incoming d'un thread.
typedef struct eRequest {
  struct eRequest *next;
  eId id;
} eRequest;

typedef struct ePending{
  struct ePending *next;
  int class;
  struct eDefinition *def;
  /*  eId id;  //!< identificateur de l'évènement.
      word tss; //!< thread responsable.
      word flags; //!< paramètres supplémentaires.
      farptr handler; //!< position de branchement.
  */
} ePending;
#endif
