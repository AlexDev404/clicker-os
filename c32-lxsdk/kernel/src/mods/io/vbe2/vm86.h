#ifndef __VM86_H
#define __VM86_H

typedef union x_regs16 {
    struct {
        word ax __attribute__ ((packed));
        word bx __attribute__ ((packed));
        word cx __attribute__ ((packed));
        word dx __attribute__ ((packed));
        word si __attribute__ ((packed));
        word di __attribute__ ((packed));
        word cflag __attribute__ ((packed));
        word _pad __attribute__ ((packed));
    } x __attribute__ ((packed));
    struct {
        byte al,ah __attribute__ ((packed));
        byte bl,bh __attribute__ ((packed));
        byte cl,ch __attribute__ ((packed));
        byte dl,dh __attribute__ ((packed));
    } h __attribute__ ((packed));
} X_REGS16;

typedef struct x_sregs16 {
        word es __attribute__ ((packed));
        word cs __attribute__ ((packed));
        word ss __attribute__ ((packed));
        word ds __attribute__ ((packed));
} X_SREGS16;

vaddr_t DOS_alloc(unsigned size);
int vm86_callBIOS(int service,X_REGS16 *in,
		  X_REGS16 *out,X_SREGS16 *s);
kStatus vm86_prepare();

#endif
