/*@ for something like "oslib2clicker" fast port */
typedef void *LIN_ADDR;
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
#define lmempeekd(_a) *((DWORD *)(_a))
#define FREE_TSS386 IATYPE_TSS
#define GRAN_16 IAFLAG_GRAN1B
#define GDT_read(sel,lim_ptr, acc_ptr, gran_ptr) segGetBase(sel)
#define GDT_place(_sel, _base, _size, _type, _gran) \
(segSet(0,(_sel=segSelect(0)),_type,l2a(_base),_size, _gran))
#define DOS_alloc(_size) kalloc(KMEM_DOS,_size)
#define lmemcpy memcpy



typedef union x_regs16 {
    struct {
        WORD ax __attribute__ ((packed));
        WORD bx __attribute__ ((packed));
        WORD cx __attribute__ ((packed));
        WORD dx __attribute__ ((packed));
        WORD si __attribute__ ((packed));
        WORD di __attribute__ ((packed));
        WORD cflag __attribute__ ((packed));
        WORD _pad __attribute__ ((packed));
    } x __attribute__ ((packed));
    struct {
        BYTE al,ah __attribute__ ((packed));
        BYTE bl,bh __attribute__ ((packed));
        BYTE cl,ch __attribute__ ((packed));
        BYTE dl,dh __attribute__ ((packed));
    } h __attribute__ ((packed));
} X_REGS16;

typedef struct x_sregs16 {
        WORD es __attribute__ ((packed));
        WORD cs __attribute__ ((packed));
        WORD ss __attribute__ ((packed));
        WORD ds __attribute__ ((packed));
} X_SREGS16;
#define lmempokew(_where,_what) *((word *)(_where))=(_what)
