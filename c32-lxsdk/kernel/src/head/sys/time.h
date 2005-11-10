#ifndef __SYS_TIME_H
#define __SYS_TIME_H

//! a time delay, expressed in milliseconds
typedef unsigned delay_t;

//! a time reference, expressed as milliseconds of uptime.
/*! difference(time_t) isa delay_t */
typedef unsigned time_t;

//! the identity of a timer, used for cancellation or reporting
typedef unsigned timeID;

void nanosleep(unsigned count);

#endif
