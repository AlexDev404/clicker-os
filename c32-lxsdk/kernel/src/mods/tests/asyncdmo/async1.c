/* -- slang -- */
/**
 * Asynchronous server test. It just install an async server
 * that provides a small video test. Launch asyncdmc just
 * after to test the server ...
 */
#define __MODULE__
#include <sys/global.h>
#include <usemod.h>
#include <sys/io.h>
#include <slang.h>

setPalette(col,r,g,b)
{
  outb(col,0x3c8);
  outb(r,0x3c9);
  outb(g,0x3c9);
  outb(b,0x3c9);

}

waitVSync()
{
  byte s=0;
  enter(DBINIT,"waitVSync");
  while (!(inb(0x3da)&8));
  leave();
}

server("async-test","test")
     _thread_("kernal") myThread;
     _queue_("default") myQueue;
     implements("check")
     method("video") __cv(void*s,void*m){
	int i;
	for (i=0;i<63;i++) {
	  setPalette(0,0,0,i);
	  waitVSync();
	}
	for (;i>=0;i--) {
	  setPalette(0,0,0,i);
	  waitVSync();
	}
     }

     end
end

service("test","default")
interface("check",{"video"});
end
