#ifndef __TIME_H
#define __TIME_H

#include <sys/events.h>
#include <sys/process.h>

enum timeMode {
  TIME_NEVER,
  TIME_ONE_SHOT,
  TIME_REPEATED,
};

typedef struct timeRequest {
  timeID id;
  delay_t deadline;
  enum timeMode mode;
  eId event;
  kProcess* proc;
  struct timeRequest *next;
} timeRequest;

#endif
