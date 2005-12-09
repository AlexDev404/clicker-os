
#ifndef __VIDEO_SCREEN_H
#define __VIDEO_SCREEN_H

namespace video {
  struct ch {
    int x, y;
    unsigned char data[0];
  };


  class font {
    int chars;
    char trans_table[256];
    struct ch *contents[256];
  public:
    font(void);
  };


  class screen {
  private:
    unsigned char *vram;
    unsigned linew;  // how many _bytes_ per line
    unsigned pixelw; // how many bytes per pixel.
    unsigned _pixwidth;
    unsigned _pitch;
  public:
    inline unsigned int pixwidth(void) { return _pixwidth; };
    inline unsigned int pitch(void) { return _pitch; };
    virtual void putpixel(unsigned char* screen, int x, int y, int color)=0;
    virtual void drawchar(unsigned char* background, unsigned char *screen,
		     int x, int y, font* font, char c)=0;
    virtual void fillrect(unsigned char *screen, 
		     unsigned char r, unsigned char g, unsigned char b,
		     unsigned char w, unsigned char h)=0;
    static screen* factory(unsigned depth);
  };
}

#endif
