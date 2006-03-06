/**********************************************************
 */
#ifndef __X86_TRACKING_H
#define __X86_TRACKING_H

struct cpuTrackState {
  dword* sp;
  dword bp;
  dword ip;
  dword gregs[5];
};


/* capture the point where the caller has been called.
 */
static inline void kaCaptureCpu(struct cpuTrackState *cts)
{
  dword *ebp;
  asm volatile("mov %%ebp,%0":"=g"(ebp),"=c"(cts->gregs[0]),"=d"(cts->gregs[1]),
	       "=b"(cts->gregs[2]),"=S"(cts->gregs[3]),"=D"(cts->gregs[4]));
  cts->bp=*ebp;
  cts->ip=*(ebp+1);
  cts->sp=ebp+2;
}

/* return to the capture point.
 * WARNING: this is quite sensible code ... we might better write it in
 * a separate ASM file :P
 */
static inline void kaRestoreCpu(struct cpuTrackState *cts)
{
  asm volatile("mov %1,%%ebp\n"
	       "mov %2,%%esp\n"
	       "jmp *%3":
	       : "a"(cts), "g"(cts->bp),"g"(cts->sp),"g"(cts->ip),
	         "c"(cts->gregs[0]),"d"(cts->gregs[1]),
	         "b"(cts->gregs[2]),"S"(cts->gregs[3]),"D"(cts->gregs[4])
	       : "esp","ebp"
	       );
}


#endif
