/* -- slang -- */
/**
 * A stupid test module that shows "hello world" on screen
 */
#include <sys/global.h>
#include "slang.h"

typedef void (printfct)(char *,...);
symbols
 group("services-var.hello")
     import("hello") char *oldhello;
     import("bye") char *oldbye;
     export("hello") char *hello="Hello World";
     export("bye") char *bye="Have a lot of fun";
 end
 group("ksyms")
     import("kprint") printfct *print;
 end
 group("system")
     import("name") char *sysname;
     import("version") int sysver;
     import("evolution") int sysev;
     import("release") int sysrel;
 end
end
server("test","hello")
     _private_ int x;
_open_ _open() {
       print("\n\nhello server starting\n");
       print("Welcome to %s %i.%i.%i\n",sysname,
	     sysver,sysev,sysrel);
       if (oldhello) hello=oldhello;
       if (oldbye) bye=oldbye;
     }
_close_ _close() {
       print("hello server closing\n");
     }
implements("default")
     method ("hello") _hello() {print("%s\n",hello); 
                                return KDSE_OK;}
     method ("bye") _bye() {print("%s\n",bye); 
                            return KDSE_OK;}
end end

init() { 
  print("Test module initialized\n");
}

service("hello","default")
     interface("default",{"hello","bye"});
end

