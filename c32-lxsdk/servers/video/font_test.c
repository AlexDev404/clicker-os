/**********************************************************
 ** embedded font-rendering engine                       **
 **------------------------------------------------------**
 ** Display texts using (possibly restricted) font embed-**
 ** ed in the server's code.                             **
 **------------------------------------------------------**
 ** Initial release: DasCandy, 02.03.05                  **
 ** Last change: Pype, 15.03.05 -- make it suit clicker  **
 **********************************************************/

#include "screen.h"

extern int embedded_font[];
extern char embedded_trans_table[];


cfont embedded={};

void font_init() {
  embedded=(cfont){
    chars: embedded_font[0],
  };
  
  {
    int i;
    void *p=embedded_font+1;
    for (i=0;i<256;i++) {
      embedded.trans_table[i]=embedded_trans_table[i];
    }
    for (i=0;i<embedded.chars;i++) {
      struct ch *ci=p;
      embedded.contents[i]=p;
      p+=sizeof(struct ch)+ci->x*ci->y;
    }
  }
}

void font_test(unsigned char *vram, struct screen_ops *scr) {
  char *ptr;
  scr->fillrect(vram,255,255,255,8,8);
  
  scr->drawchar(vram,vram,0,0,&embedded,'A');

  scr->fillrect(vram,0,0,255,8,8);

  { 
    char *where=vram;
    int x=0;
    for (ptr="Video Server 0.1 ready.";*ptr;ptr++,x+=8) {
      scr->drawchar(where+(200+x)*3+200*2400,where,200+x,200,&embedded,*ptr);
      scr->fillrect(vram,0,0,255-x,8,8);
    }
    
  }
}

