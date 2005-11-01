@plugin "resource.pl","list.pl"

#include <sys/streams.h>

enum kernelStreamModes {
    KS_READER=1,
    KS_WRITER=2,
};

enum kernelStreamOps {
  KS_CHECK=1,
  KS_DISMISS=2,
  KS_PREPARE=4,
  KS_SUBMIT=8,
  KS_WAIT=16,
};

@resource kernelStream as "STRM" {
  
  private {
    ksBox *box;
    ksWin *win;
    unsigned mode;
  }

  create(unsigned window_size, unsigned pool_size, unsigned mode) {
    static moObject={&moStreamWindowClass};
    pgAreaInfo *area;

    /* sizeup the window to an integer number of pages */
    if (window_size & PG_SIZE) window_size=(window_size & ~PG_SIZE)+PG_SIZE;

    if (pool_size & PG_SIZE) pool_size=(pool_size & ~PG_SIZE)+PG_SIZE;
    box=ksCreateBox(pool_size);
  }
}
