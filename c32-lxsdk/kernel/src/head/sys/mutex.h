/*********************************************************************/
/*! \file
 ** \brief Primitives for semaphores access                         **
 **-----------------------------------------------------------------**
 ** defines the kTestAndSet() and kCurrent() procedures as asm      **/
/**-----------------------------------------------------------------**
 ** initial release: PYPE -- 12/9/00 - IA32 support                 **
 ** last debug:                                                     **
 ** last changes: pype -- 17.04.01 - syslocks (spinlock + cli)      **
 **  pype -- 06.05.01 - spinlocks modified to be < 32 bits          **
 *********************************************************************/
#ifndef __MUTEX_H
#define __MUTEX_H

//! enhanced mutex
/*! allows nested lock by the same process
  without hooking CPU.
  \see kLockA, kLock, kUnlock
*/
typedef struct ke_mutex {
  byte mutex; //! the byte we will kTestAndSet()
  byte level; //! the nest level of the mutex
  word task; //! the current holder of the mutex
} ke_mutex;

#ifdef __IA32__
//! try to set a byte (address-given) to 1 and return its previous value. 
/*! This is guaranteed to be an atomic action.
*/
static __inline__ byte kTestAndSet(byte *b)
{
  byte ret;
  asm volatile("movb $1,%0;xchgb %0,%1":
	       "=a" (ret) :
	       "m" (*b));
  return ret;
}

#endif /* __IA32__ */


//! locks the mutex M for the current task.
void kLock(ke_mutex *m);
//! locks the mutex M as anonymous
void kLockA(ke_mutex *m);
//! unlocks an extended mutex
void kUnlock(ke_mutex *m);

//! usual lock - microkernel only
/*! WARNING: this structure must NOT go over 32 bits
     it's - among others - used in the descriptor tables or something
     similar. 
    \see kSysLock(), kSysUnlock()
*/
//! these informations are useful only for multi-process architectures.
typedef struct kMutex{
//#ifdef __MULTIPROCESSORS_SUPPORT__
  byte lock;
  byte state;
//#endif
} kMutex;

//! locks the CPU to prevent task switch
/*! WARNING: you MUST pair this with kSysUnlock. consider them syntacticly
 *  as if they were brackets
 */
#ifdef __IA32__
#ifndef __MULTIPROCESSORS_SUPPORT__
#define kSysLock(m) { dword __flags; asm volatile("pushf;cli;pop %0":"=g"(__flags))
#else
#define kSysLock(m) { union {dword d;byte b[4];} __flags; \
asm volatile("pushf;cli"); while(kTestAndSet(&((m)->lock))); \
asm volatile("pop %0":"=g"(__flags.d)); (m)->state=__flags.b[1];\
}
#endif


//static __inline__
//! unlocks the CPU so that task switches can occur again.
/*! WARNING: you MUST pair this with kSysUnlock. consider them syntacticly
 *  as if they were brackets
 */

#ifdef __MULTIPROCESSORS_SUPPORT__
#define kSysUnlock(m) { union {dword d; byte b[4];} __flags; \
asm volatile("pushf; pop %0":"=g"(__flags.d)); \
__flags.b[1]=(__flags.b[1]&(~2))|((m)->state&0x2); \
asm volatile("push %0"::"g"(__flags.d); \
(m)->lock=0;  asm volatile("popf");}
#else
#define kSysUnlock(m) asm volatile("push %0;popf"::"g"(__flags)); }
#endif


#endif /* __IA32__ */
#endif /* __SEMAPHORE_H */
