#ifndef __PPOS_H
#define __PPOS_H

struct ppoEntry;

typedef void* (ppoCloneFct)(void *ref, struct ppoEntry *pe);

//! method for a 2-step cloner that will restore the object.
/*! - must free pe->temp
 *  - should use pe->reference as the new re-created object
 *  - ppoAllocation of the reference is taken into account
 *  - should return PPO_FAILURE if restoration wasn't possible
 */
typedef void* (ppoRestoreFct)(void *tmp, struct ppoEntry *pe);


//! describe a persistent object.
struct ppoEntry {
  char *pname;     //!< a nice printname ...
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
#define PPO_FAILURE (void*)-1


//! include this macro to let PPO alloc the reference for you
#define PPO_AUTOALLOC(size) osize:size, reference:NULL

//! include this macro if you know the size a priori
#define PPO_AT(ad,sz) osize:size, reference:ad

//! include this macro to let PPO pick a unique pname for you
#define PPO_AUTONAME pname: "ppo@" __FUNCTION__ ":" __LINE__

//! include this macro to select a two-steps cloning
/*! in this cloning mode, the 'backup' function will be
 *  responsible for allocating a kernel memory slice to 
 *  store the temporary data and release that slice 
 *  when the 'restore' is called.
 */
#define PPO_SERIALIZE(b, r) backup:b, restore:r

//! include this macro to select a plain copy cloning.
#define PPO_PLAINCOPY(size) tsize:size, backup:NULL, restore:NULL

#endif
