#include <ata.h>
#include <disk.h>

void _nanosleep(unsigned count);

void ataRegister(kdsNamer *where, char *name, ioAtaDeviceNfo *nfo);
kStatus ataQueueInit();

void _printable_status(byte status, char *target);
