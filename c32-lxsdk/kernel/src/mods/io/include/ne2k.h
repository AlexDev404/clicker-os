#ifndef __IO_NE2K_H
#define __IO_NE2K_H

/* NE2000 specific implementation registers */
#define NE_RESET                0x1f        /* Reset */
#define NE_DATA                 0x10        /* Data port (use for PROM) */

typedef struct ne2kDevice{
   ioDeviceNfo *dev;
}ne2kDevice ;

#endif
