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

// returns whether send was successful or not.
#define __ssbegin(n,x...) static inline dword syssend##n(unsigned port , ##x)

// returns the 'reply port' if any.
#define __srbegin(n,x...) static inline dword sysrecv##n(unsigned port , ##x)

__ssbegin(0) {
  dword ret;
  asm volatile("int $0x32":"=a"(ret):"D"(port));
  return ret;
}

__ssbegin(1, dword m0) {
  dword ret;
  asm volatile("int $0x32":"=a"(ret):"D"(port),"0"(m0):"%ecx","%edx","%ebx");
  return ret;
}

__ssbegin(2, dword m0, dword m1) {
  dword ret;
  asm volatile("int $0x32":"=a"(ret):"D"(port),"0"(m0),"c"(m1):"%ebx","%edx");
  return ret;
}

__ssbegin(3, dword m0, dword m1, dword m2) {
  dword ret;
  asm volatile("int $0x32":"=a"(ret):"D"(port),"0"(m0),"c"(m1),"d"(m2):"%ebx");
  return ret;
}


/*
#define PORTrecv4(resource,_m0,_m1,_m2,_m3) asm volatile("int $0x31":"=a"(_m3),"=b"(_m0),"=d"(_m1),"=c"(_m2):"0"(resource+0x20000):"%edi")
*/
/* code is transferred into EAX register -- and received as data1 
 * data0 into ECX,                       --              as data2
 * data1 into EDX                                        as code
 * data2 into EBX ...                                    as data0
 */
__ssbegin(4, dword m0, dword m1, dword m2, dword m3) {
  dword ret;
  asm volatile("int $0x32":"=a"(ret):"D"(port),
	       "b"(m0),"d"(m1),"c"(m2),"0"(m3));
  return ret;
}

__srbegin(0) {
  dword ret;
  asm volatile("int $0x34":"=D"(ret):"S"(port):"%eax","%ebx","%ecx","%edx");
  return ret;
}

__srbegin(1, dword *m0) {
  dword ret;
  asm volatile("int $0x34":"=a"(*m0),"=D"(ret):"S"(port):"%ebx","%ecx","%edx");
  return ret;
}

__srbegin(2, dword *m0, dword *m1) {
  dword ret;
  asm volatile("int $0x34":"=a"(*m0),"=c"(*m1),"=D"(ret):"S"(port):"%ebx","%edx");
  return ret;
}

__srbegin(3, dword *m0, dword *m1, dword *m2) {
  dword ret;
  asm volatile("int $0x34":"=b"(*m0),"=d"(*m1),"=c"(*m2),"=D"(ret):"S"(port):"%eax");
  return ret;
}
__srbegin(4, dword *m0, dword *m1, dword *m2, dword *m3) {
  dword ret;
  asm volatile("int $0x34":"=b"(*m0),"=d"(*m1),"=c"(*m2),"=a"(*m3),"=D"(ret):"S"(port));
  return ret;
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
