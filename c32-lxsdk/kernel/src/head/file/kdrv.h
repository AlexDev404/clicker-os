#ifndef __FILE_KDRV_H
#define __FILE_KDRV_H

#include <file/kmod.h>

#define KDRV_MAGIC WORD('K','D','R','V')

struct kdrv_header {
  byte bus_offset;
  byte features_offset;
  byte nbfeatures;
  int :8; // padding.
  char data[0];
};

#endif
