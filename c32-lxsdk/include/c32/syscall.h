/*********************************************************************
 ** Geek magic to produce system call macros.                       **
 **-----------------------------------------------------------------**
 ** so far, only a single return value is supported, but we could   **
 ** actually offer more than this ...                               **
 **-----------------------------------------------------------------**
 ** Initial release : Pype, long time ago                           **
 ********************************************************************/

#ifndef __SYSCALL_H
#define __SYSCALL_H

#define __ssbegin(n,x...) static inline void syssend##n(unsigned port , ##x)
#define __srbegin(n,x...) static inline void sysrecv##n(unsigned port , ##x)

__ssbegin(0) {
  dword ret;
  asm volatile("int $0x32":"=a"(ret):"D"(port));
  return ret;
}

__ssbegin(1, dword m0) {
  asm volatile("int $0x32":"=a"(ret):"D"(port),"0"(m0));
  return ret;
}

__ssbegin(2, dword m0, dword m1) {
  dword ret;
  asm volatile("int $0x32":"=a"(ret):"D"(port),"a"(m0),"c"(m1));
  return ret;
}

__ssbegin(3, dword m0, dword m1, dword m2) {
  dword ret;
  asm volatile("int $0x32"::"D"(port),"a"(m0),"c"(m1),"d"(m2));
  return ret;
}
__ssbegin(4, dword m0, dword m1, dword m2, dword m3) {
  dword ret;
  asm volatile("int $0x32"::"D"(port),"a"(m0),"c"(m1),"d"(m2),"b"(m3));
  return ret;
}

__srbegin(0) {
  dword ret;
  asm volatile("int $0x34"::"S"(port));
  return ret;
}

__srbegin(1, dword m0) {
  dword ret;
  asm volatile("int $0x34":"=a"(m0):"S"(port));
  return ret;
}

__srbegin(2, dword *m0, dword *m1) {
  asm volatile("int $0x34":"=a"(m0),"=c"(m1):"S"(port));
}

__srbegin(3, dword *m0, dword *m1, dword *m2) {
  asm volatile("int $0x34":"=a"(m0),"=c"(m1),"=d"(m2):"S"(port));
}
__srbegin(4, dword *m0, dword *m1, dword *m2, dword *m3) {
  asm volatile("int $0x34":"=a"(m0),"=c"(m1),"=d"(m2),"=b"(m3):"S"(port));
}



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
#undef __srbegin
#undef __ssbegin

void * userAddress( word selector, dword target , int size , int writable ) ;

#endif
