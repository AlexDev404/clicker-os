#ifndef __PPOS_H
#define __PPOS_H


typedef void* (ppoCloneFct)(void *ref, struct ppoEntry *pe);
typedef void* (ppoRestoreFct)(void *tmp, struct ppoEntry *pe);


struct ppoSnapshot {
  void *temp;
  int size;
};

//! describe a persistent object.
struct ppoEntry {
  char *pname      //!< a nice printname ...
  void *reference; //!< the target address of the ppo.
  void *temp;      //!< the address of the temporary object
  short osize;     //!< size of the object (while in use)
  short tsize;     //!< size of the temporary object (0 if no copy needed)
  ppoCloneFct *backup;    //!< creates temp from reference (plain copy if null)
  ppoRestoreFct *restore; //!< re-creates object from temp
};
void* ppoAlloc(int size);
kStatus ppoRegister(struct ppoEntry *me);

#define PPO_ENTRIES 32
#define PPO_FAILURE

#endif
