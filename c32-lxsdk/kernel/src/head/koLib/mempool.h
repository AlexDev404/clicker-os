/**************************************************************
 ** Memory Pool Abstractor                                   **
 **----------------------------------------------------------**
 ** The kPool is an object that abstract a memory provision  **
 ** mechanism.                                               **
 *************************************************************/

#ifndef __MEM_POOL_H
#define __MEM_POOL_H

typedef void* kPoolAllocFct(void* pool, unsigned size);
typedef void  kPoolFreeFct (void* pool, void* ptr);

typedef struct kPool {
  kPoolAllocFct* alloc;
  kPoolFreeFct*  free;
  void* heap;
} kPool;

static inline void* kNew(kPool* pool, unsigned size) {
  return pool->alloc(pool->heap, size);
}

static inline void kDel(kPool* pool, void* ptr) {
  pool->free(pool->heap, ptr);
}

#endif
