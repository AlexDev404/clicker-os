
#ifndef __MEM_NOEXPORT
#define __MEM_NOEXPORT

//#define __PARANOIA__

#ifdef __COMPONENT__
#define __COMPONENT__ EINSTEIN
#error "__component__ already defined"
#else
#define __COMPONENT__ EINSTEIN
#endif

#include <mem/paging.h>
#include <mem/memmap.h>
#include <x86/descrtbl.h>

ia32_descriptor *_segGet(word sel, word ldt);

static inline pgEntry *pgMapEntry(register vaddr_t apos)
{
  return (pgEntry*)a2l((vaddr_t)0xff800000+(apos>>12)*sizeof(pgEntry));
}

static inline pgEntry *pgMapEntryNo(register mmAddr_t pos)
{
  return (pgEntry*)a2l(((vaddr_t)0xff800000)+pos*sizeof(pgEntry));
}

moObject moDefaultPool;


#endif
