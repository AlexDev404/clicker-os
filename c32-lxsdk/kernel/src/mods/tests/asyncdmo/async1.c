/**
 * Asynchronous server test. It just install an async server
 * that provides a small video test. Launch asyncdmc just
 * after to test the server ...
 */
@plugin "client.pl"

#include <sys/io.h>

using "test":check as vid;

void setPalette(col,r,g,b)
{
  outb(col,0x3c8);
  outb(r,0x3c9);
  outb(g,0x3c9);
  outb(b,0x3c9);

}

void waitVSync()
{
  enter(DBINIT,"waitVSync");
  while (!(inb(0x3da)&8));
  leave();
}

server "test" {
  with thread myThread="kernal";
  with queue myQueue="default";
  implements check {
    method video(void*s,message m){
      int i;
      for (i=0;i<63;i++) {
	setPalette(0,0,0,i);
	waitVSync();
      }
      for (;i>=0;i--) {
	setPalette(0,0,0,i);
	waitVSync();
      }
      return KDSE_OK;
    }
  }
}
