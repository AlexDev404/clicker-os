#include <sys/global.h>
#include "slang.h"

symbols
 group("interfaces.hello")
     import("hello") char *oldhello;
     import("bye") char *oldbye;
     export("hello") char *hello="Hello World";
     export("bye") char *bye="Have a lot of fun";
 end
end

client("debug","default") cDebug;

server("test","hello")
     _private_ int x;
_open_ _open() {
       printf("hello server starting\n");
       if (oldhello) hello=oldhello;
       if (oldbye) bye=oldbye;
     }
_close_ _close() {
  printf("hello server closing\n");
}
implements("default")
     method ("hello") _hello() {printf("%s",hello);}
method ("bye") _bye() {printf("%s",bye);}
end
end


service("hello","default")
     interface("default",{"hello","bye"});
end


int main() {
    _open();
    _close();
}

