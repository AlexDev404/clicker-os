#ifndef __PPOS_H
#define __PPOS_H


struct ppoEntry {
  void *reference; //!< the target address of the ppo.
  void *temp; //!< temporary location in case of two-step cloning.
  int size; //!< size for two-step cloning (0 for one-step cloning).
  void (*clone)(struct ppoEntry *pe); //!< the second step.
};
void* ppoAlloc(int size);
kStatus ppoRegister(struct ppoEntry *me);
#define PPOS_ENTRIES 32

#endif
