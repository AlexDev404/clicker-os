/**
 * This is the client part of asynchronous servers demo.
 * it just sends a message to the server. If installed, 
 * it will run a small blink animation on the screen, but
 * you'll notice the "module loaded" message occurs before
 * the animation ends, which means it is run on another 
 * thread...
 */

@plugin "client.pl"
#include <sys/display.h>
client "test":check as test;

kStatus init() {
  enter(DBINIT,"asynchronous::client");
  kprint("sending a video check message");
  testVideo();
  return intleave(SUCCESS);
}
