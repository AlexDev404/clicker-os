struct ch {
  int x, y;
  unsigned char data[0];
};


typedef struct font {
  int chars;
  char trans_table[256];
  struct ch *contents[256];
} cfont;


struct screen {
  unsigned char *vram;
  unsigned linew;  // how many _bytes_ per line
  unsigned pixelw; // how many bytes per pixel.
};

struct screen_ops {
  void (*putpixel)(unsigned char* screen, int x, int y, int color);
  void (*drawchar)(unsigned char* background, unsigned char *screen,
		   int x, int y, cfont* font, char c);
  void (*fillrect)(unsigned char *screen, 
		unsigned char r, unsigned char g, unsigned char b, 
		unsigned char w, unsigned char h);
};

