#include <strings.h>
#include <string.h>
#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#define __USE_SIGNAL__

#ifdef __THREADS__
#include <errno.h>
#include <pthread.h>

#endif


char *signame[]={
  "unknown  (00)",
  "SIGHUP   (01)",
  "CTRL+C   (02)",
  "SIGQUIT  (03)",
  "illegal instruction",
  "-bp trap-(05)",
  "abort    (06)",
  "bus error(07)",
  "float exception",
  "SIGKILL  (09)",
  "--user-- (10)",
  "Segfault (11)",
  "--user-- (12)",
  " Broken Pipe ",
  " timer ALaRM ",
  "SIGTERM  (15)",
  "-unknown-(16)",
  "child RIP(17)",
  "continue (18)",
  "run stop (19)",
  "tty stop (20)",
  "TTY lost (21)",
  "TTY lost (22)",
  "!urgent! (23)",
  "cpuXceed (24)",
  "diskXceed(25)",
  "VT alarm (26)",
};

unsigned lastebp=0;

unsigned *mainframe=NULL;

void _bt(unsigned *ebp, unsigned eip){
  int i;
  char command[512];
  //  unsigned eip=0;

  unsigned* top=ebp;

  fprintf(stderr,"### ------------------------\n");
  if (!ebp) asm volatile ("mov %%ebp,%0":"=g"(ebp));
  for (i=0; ebp && ((unsigned)ebp>lastebp);i++) {
    if (!top && i==2) {
	    int j;
	    fprintf(stderr,"<signal handler>\n[");
	    for (j=0;j<32;j++) fprintf(stderr,"0x%x ",*(ebp+j));
	    fprintf(stderr,"]\n");
	    eip=*(ebp+17);
    }

    fprintf(stderr,"### (%i %x %x)\n",getpid(),(unsigned)ebp, (unsigned)eip);

    if (eip) {
      snprintf(command,512,"./callresolve.pl %i %x %x %x %x %x %x",getpid(),
	       (unsigned)ebp,(unsigned)eip,*(ebp+2),*(ebp+3),*(ebp+4),*(ebp+5));
      system(command);
    }
    eip=*(ebp+1);
    lastebp=(unsigned)ebp;
    if (lastebp==0xffffffff) break;
    ebp=(unsigned*)*ebp;
  }
  fprintf(stderr,"ends at ebp=%x\n\n",(unsigned)ebp);
  fprintf(stderr,"------------------------\n");
}


void ft() {
  unsigned *stack=mainframe;
  unsigned *prev;
  char command[512];

  if (lastebp>(unsigned)stack) lastebp=0;
  fprintf(stderr,"foretrace pid %i (%x until %x):\n---------------\n",
	  getpid(),
	  (unsigned)mainframe,(unsigned)lastebp);

  while(stack && ((unsigned)stack>lastebp)) {
    fprintf(stderr,"scanning from %x",(unsigned)stack);
    for (prev=stack; *stack!=(unsigned)prev ; stack--);
    if (prev==stack) break;
    if (*(stack+1)<0x08000000) break;
    if (*(stack+1)) {
      snprintf(command,512,"./callresolve.pl %i %x %x %x %x %x %x",
	       getpid(), // pid
	       (unsigned)stack, // ebp
	       *(stack+1), // eip
	       *(stack+2),*(stack+3),*(stack+4),*(stack+5)); //args ?
      fprintf(stderr,"((%s))\n",command);
      system(command);
      prev=stack;
    }

  }
}


char *segv_operation="<unknown>";
void **segv_data[4]={};

int nested=0;

void *sd(int i)
{
  char *s;
  int j;
  for (j=0, s=segv_operation; s; s=strchr(s,'%'), j++) if (j) s++;
  if (i>=j-1) return NULL;
  return (segv_data[i]?*(void**)segv_data[i]:NULL);
}


void segfault_action(int n, siginfo_t *info, void *x)
{
  char command[512];
  if (!nested) {
    nested++;
    fprintf(stderr,"SIGNAL %i CAUGHT\a\n",n);
    fprintf(stderr,"faulty address is %x",(unsigned)info->si_addr);

    snprintf(command,512,"./callresolve.pl %i 0 %x %x 0 0 0",
	     getpid(),(unsigned)info->si_addr,(unsigned)info->si_ptr);
    system(command);
    _bt(NULL,0);
    ft();
  }
  exit(-1);
}

#ifdef __THREADS__
pid_t faulty=0;
pthread_mutex_t segv_mutex;
#endif

void segfault_handler(int n)
{
  //  char command[512];
  struct sigcontext *sc=(struct sigcontext*)(&n+1);
#ifndef __THREADS__
  if (!nested) {
    fflush(stdout);
    nested++;
#else
  switch (pthread_mutex_lock(&segv_mutex)) {
  case 0:
#endif

    fprintf(stderr,"### (%i) SIGNAL %i CAUGHT\a\n",getpid(),n);
    fprintf(stderr,"### %s\n",signame[n]);
    fprintf(stderr,"eip=%lx, ebp=%lx\neax=%lx, ebx=%lx, ecx=%lx, edx=%lx\n"
	    "esi=%lx, edi=%lx\n",sc->eip, sc->ebp, sc->eax,sc->ebx, sc->ecx, 
	    sc->edx, sc->esi, sc->edi);
    //    snprintf(command,512,"./callresolve.pl %i %x %x %x %x %x %x",getpid(),
    //	     (unsigned)sc->ebp,(unsigned)sc->eip,0,0,0,0);
    //    fprintf(stderr,"### issueing %s\n",command);
    //    system(command);

    fprintf(stderr,"### backtrace pid %i:\n",getpid());

    _bt((unsigned*)sc->ebp, (unsigned)sc->eip);

    fprintf(stderr,"\nLast Operation %s ---->>\n",segv_operation);
    fprintf(stderr,segv_operation, sd(0),sd(1),sd(2),sd(3));
    fprintf(stderr,"\n<<-----\n");
#ifndef __THREADS__
    nested--;
  } else {
#else
    pthread_mutex_unlock(&segv_mutex);
    break;
  case EDEADLK:
    pthread_mutex_unlock(&segv_mutex);
#endif
    fprintf(stderr,"NESTED SEGFAULT %i IN %i\a\n",nested,getpid() );
  }
#ifndef __THREADS__
  exit(-1);
#else
  pthread_exit((void*)-1);
#endif
}


void segv_setup() 
{
#ifdef __THREADS__
  {
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr,PTHREAD_MUTEX_ERRORCHECK_NP);
    pthread_mutex_init(&segv_mutex, &attr);
  }
#endif

#ifdef __USE_SIGNAL__
  signal(SIGSEGV,segfault_handler);
   if (!getenv("SEGV_NO_SIGPIPE"))
     signal(SIGPIPE,segfault_handler);
 if (getenv("SEGV_DO_SIGINT")) {
    signal(SIGINT,segfault_handler);
    signal(SIGKILL,segfault_handler);
    signal(SIGQUIT,segfault_handler);
  } 
 unsetenv("SEGV_DO_SIGINT");
 
 signal(SIGABRT,segfault_handler);
#else
 struct sigaction handler;
  
  handler.sa_sigaction=segfault_action;
  handler.sa_flags=SA_SIGINFO;
 

  sigaction(SIGSEGV,&handler,NULL);
  if (!getenv("SEGV_NO_SIGPIPE"))
     sigaction(SIGPIPE,&handler,NULL);
  sigaction(SIGABRT,&handler,NULL);
#endif
}


void setmainframe() {
  unsigned *ebp;
  asm volatile ("mov %%ebp,%0":"=g"(ebp));
  fprintf(stderr,"main() has frame at %x\n",*ebp);
  mainframe=(unsigned*)*ebp;
}

