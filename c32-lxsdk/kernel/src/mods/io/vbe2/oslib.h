/*@ for something like "oslib2clicker" fast port */
#define LIN_ADDR vaddr_t
typedef short CONTEXT;
#define DWORD dword
#define WORD word
#define BYTE byte
#define TSS ia32Tss
#define get_TR() kCurrentTask()
#ifdef __DEBUG__
#define __LL_DEBUG__
#endif
#define message anykey(); kprint
#define lmempeekd(_a) *((DWORD *)a2l(_a))
#define FREE_TSS386 IATYPE_TSS
#define GRAN_16 IAFLAG_GRAN1B
#define GDT_read(sel,lim_ptr, acc_ptr, gran_ptr) segGetBase(sel)
#define GDT_place(_sel, _base, _size, _type, _gran) \
(segSet(0,(_sel=segSelect(0)),_type,l2a(_base),_size, _gran))
#define lmemcpy memcpy

#define lmempokew(_where,_what) *((word *)a2l(_where))=(_what)
