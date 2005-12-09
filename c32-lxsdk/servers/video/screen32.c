#include "screen.h"

/* only valid for 800x600x32bpp */
static void putpixel(unsigned char* screen, int x,int y, int color)
{
  unsigned where=x*4+y*3200;
  screen[where]=color&255;
  screen[where+1]=(color>>8)&255;
  screen[where+2]=(color>>16)&255;
}

static void draw_char(unsigned char *background, unsigned char* screen, 
		      int x, int y, cfont *font, char c) {
  struct ch *ci = font->contents[font->trans_table[c]];
  int xi, yi;
  unsigned w=ci->x, h=ci->y;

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
      background+=4;
    }
    background+=3200-8*4;
  }
}

static void fillrect(unsigned char *vram, unsigned char r, unsigned char g, unsigned char b, unsigned char w, unsigned char h) {
  unsigned char *where = vram;
  int i,j;
  for (i=0;i<w;i++) {
    for (j=0;j<h;j++) {
      //putpixel(vram,64+j,64+i,(r<<16)+(g<<8)+b);
      
      where[j*4]=r;
      where[j*4+1]=g;
      where[j*4+2]=b;
    }
    where+=3200;
  }
}

struct screen_ops Screen32={
  putpixel,
  draw_char,
  fillrect,
};
