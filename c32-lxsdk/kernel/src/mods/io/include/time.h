#ifndef __TIME_H
#define __TIME_H

#include <sys/ports.h>
#include <sys/process.h>

enum timeMode {
  TIME_NEVER, //!< do nothing
  TIME_SINGLE_EVENT, //!< send an event when the deadline is reached
  TIME_REPEATED_EVENT, //!< send an event every period.
  TIME_NOTIFY, //!< increase a kernel variable.
};

typedef struct timeRequest {
  timeID id;
  delay_t deadline;
  enum timeMode mode;
  union {
    kPort port;
    //    eId event;
    byte* byte;
  } signal;
  kProcess* proc;
  struct timeRequest *next;
} timeRequest;

#endif
