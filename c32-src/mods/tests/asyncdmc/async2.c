/* -- slang -- */
/**
 * This is the client part of asynchronous servers demo.
 * it just sends a message to the server. If installed, 
 * it will run a small blink animation on the screen, but
 * you'll notice the "module loaded" message occurs before
 * the animation ends, which means it is run on another 
 * thread...
 */
#define __MODULE__
#include <sys/global.h>
#include <usemod.h>
#include <slang.h>

client("test","check") testClient;

init() {
  enter(DBINIT,"asynchronous::client");
  kprint("sending a video check message");
  kdsInvoque(testClient,1,NULL);
  return intleave(SUCCESS);
}
