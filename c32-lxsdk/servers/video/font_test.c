/**********************************************************
 ** embedded font-rendering engine                       **
 **------------------------------------------------------**
 ** Display texts using (possibly restricted) font embed-**
 ** ed in the server's code.                             **
 **------------------------------------------------------**
 ** Initial release: DasCandy, 02.03.05                  **
 ** Last change: Pype, 15.03.05 -- make it suit clicker  **
 **********************************************************/


struct ch {
  int x, y;
  unsigned char data[0];
};

typedef struct font {
  int chars;
  char trans_table[256];
  struct ch *contents[256];
} cfont;

extern int embedded_font[];
extern char embedded_trans_table[];


/* only valid for 800x600x16M */
static putpixel(unsigned char* screen, int x,int y, int color)
{
  unsigned where=x*3+y*2400;
  screen[where]=color&255;
  screen[where+1]=(color>>8)&255;
  screen[where+2]=(color>>16)&255;
}

/*
  void draw_fill(int x, int y, int w, int h, int c) {
  int i, j;
  for (i=x; i<x+w; i++) {
  for (j=y; j<y+h; j++) {
  putpixel(screen, i, j, c);
  }
  }
  }
*/

static void draw_char(unsigned char *background, unsigned char* screen, 
		      int x, int y, cfont *font, char c) {
  struct ch *ci = font->contents[font->trans_table[c]];
  int xi, yi;
  unsigned w=/*ci->x*/8, h=/*ci->y*/8;

  for (yi=0; yi<8; yi++) {
    for (xi=0; xi<8; xi++) {
      unsigned r=0, g=0, b=0, cc, t;
      unsigned color[]={256,256,256};
      // extract pixel from background
      // assume static 8x8 background, horrible assumption
      // get transparency amount, scale old values accordingly
      t = ci->data[xi + yi * w];
      r = ((unsigned)background[2]) * (256-t);
      g = ((unsigned)background[1]) * (256-t);
      b = ((unsigned)background[0]) * (256-t);
      
      // assumption:
      
      // add new scaled color values
      r += color[2] * t;
      g += color[1] * t;
      b += color[0] * t;
      // divide all by 255 (scale factor). For speedup & error, shift right by 8.
      r = (r>>8)&255; g = (g>>8)&255; b=(b>>8)&255;

      putpixel(screen, x+xi, y+yi, (r << 16) + (g << 8) + (b));
      background+=3;
    }
    background+=2400-8*3;
  }
}

void stupid_test(unsigned char *vram, unsigned char r, unsigned char g, unsigned char b) {
  unsigned char *where = vram;
  int i,j;
  for (i=0;i<8;i++) {
    for (j=0;j<8;j++) {
      //  putpixel(vram,64+j,64+i,(r<<16)+(g<<8)+b);
      
      where[j*3]=r;
      where[j*3+1]=g;
      where[j*3+2]=b;
    }
    where+=2400;
  }
}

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

void font_test(unsigned char *vram) {
  char *ptr;
  stupid_test(vram,255,255,255);
  
  draw_char(vram,vram,0,0,&embedded,'A');

  stupid_test(vram,0,0,255);

  { 
    char *where=vram;
    int x=0;
    for (ptr="Video Server 0.1 ready.";*ptr;ptr++,x+=8) {
      draw_char(where+(200+x)*3+200*2400,where,200+x,200,&embedded,*ptr);
      stupid_test(vram,0,0,255-x);
    }
    
  }
}

