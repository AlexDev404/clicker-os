/***
 * Auto-generate the kernel.cfg file we need...
 */

// small trick to avoid "redifining LOG" error messages.
#define __ERROR_H
#define __TOOLS__
#include <stdlib.h>
#define __NO_STD_TYPES__
#include <sys/ktypes.h>
#include <sys/sos.h>
#include <stdio.h>

//! values are ripped out of current kernel.cfg
kInitHeader config={
  magic:'C'+256*'C'+65536*'f'+256*65536*'g',
  config:mkVersion(SOS_VERSION_MINOR,SOS_VERSION_MAJOR),
  kernel:mkVersion(1,1),
  flags:KFLG_PAGING|KFLG_OLDCRT|KFLG_DISKIMG,
  gdtsize:0x60,
  idtsize:0x40,
  sysmem:0x10000,
  usermem:0x100000,
  memmap:mkVersion(2,0),
  paging:mkVersion(1,0),
  consolebase:(void*)0xb8000,
  nbconsole:4,
  future:{0x7878,0x7878,0x7878,0x7878,0x7878,0x7878,0x7878},
};


int filesize(char *fname) {
  FILE *f=fopen(fname,"r");
  int lng;
  if (f && fseek(f,0,SEEK_END)!=-1) {
    lng=ftell(f);
    fprintf(stderr,"%s = %x bytes\n",fname,lng);
    if (lng % 512) lng=lng+(512-(lng%512));
  } else {
    fprintf(stderr,"WARNING! cannot open %s\n",fname);
    exit(-1); 
  }
  fclose (f);
  return lng;
}
  


int main(int argc, char* argv[]) {
  int sos_size=filesize("sos.bin");
  int kernsize=filesize("kernel.kof");
  int disksize=filesize("ramdisk.sfs");
  int pos;
  int i=1;
  
  while (argc>1) {
    if (strcmp(argv[i],"-s3")==0) config.flags&= ~KFLG_OLDCRT;
    i++;
    argc--;
  }
  
  fprintf(stderr,"SOS : %i blocks, KERNEL: %i blocks, RAMDISK: %i blocks\n",
	 sos_size/512, kernsize/512, disksize/512);
  pos = 36+sos_size/512;
  memcpy(config.kernelname,&pos,sizeof(int));
  pos +=kernsize/512;
  memcpy(config.diskimage,&pos,sizeof(int));
  fwrite(&config, sizeof(kInitHeader),1,stdout);

  if (kernsize+disksize>481*1024)
    fprintf(stderr,
	    "WARNING: total size is over %iK, make it smaller or upgrade to SOS-G\a\n",
	    481);

  exit(0);
}
  
