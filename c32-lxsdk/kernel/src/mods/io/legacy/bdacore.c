/*
   moving core functions out of ps2mouse driver
   whyme_t 22:03:05
*/
@plugin "symbols.pl","client.pl"

#include <sys/io.h>

#define DONE SUCCESS+1

symbols "bdacore";

group "ksyms.io.ps2" {

  void public mouseWait(byte a_type)
    {
      dword _time_out=500000; // changing 100000 to 500000. according to Mobius.
      if(a_type==0){
	while(_time_out--) //Data
	  if((inb(0x64) & 1)==1)
	    return;
	return;
      } else{
	while(_time_out--) //Signal
	  if((inb(0x64) & 2)==0)
	    return;
	return;
      }
    }
  
  void public mouseWrite(byte a_write)
    {
      mouseWait(1);
      outb(0x64,0xD4);
      mouseWait(1);
      outb(0x60,a_write);
    }
  
  byte public mouseRead()
    {
      mouseWait(0);
      return inb(0x60) ;
    }

}
