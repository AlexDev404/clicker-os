#ifndef __SYSCALL_H
#define __SYSCALL_H

#define __sc(rid,mid) "int $0x31":"=a"(ret):"0"(rid+((mid)<<16))
#define __scbegin(n,x...) static inline dword syscall##n(word rid,word mid , ## x) { dword ret;
#define __scend return ret;}
__scbegin(0)
  asm volatile(__sc(rid,mid));
__scend

__scbegin(1,dword p1)
  asm volatile(__sc(rid,mid),"b"(p1));
__scend

__scbegin(2,dword p1, dword p2)
     asm volatile(__sc(rid,mid),"b"(p1),"c"(p2));
__scend


__scbegin(3,dword p1, dword p2, dword p3)
     asm volatile(__sc(rid,mid),"b"(p1),"c"(p2),"d"(p3));
__scend

__scbegin(4,dword p1, dword p2, dword p3, dword p4)
     asm volatile(__sc(rid,mid),"b"(p1),"c"(p2),"d"(p3),"S"(p4));
__scend

__scbegin(5,dword p1, dword p2, dword p3, dword p4, dword p5)
     asm volatile(__sc(rid,mid),"b"(p1),"c"(p2),"d"(p3),"S"(p4), "D"(p5));
__scend

#undef __sc
#undef __scbegin
#undef __scend

void * userAddress( word selector, dword target , int size , int writable ) ;

#endif
