/***********************************************************************
 ** Limited version of GNU stdarg.h macroset.                         **
 **-------------------------------------------------------------------**
 */

#ifndef __ARGS_H
#define __ARGS_H
#ifdef __IA32__
typedef void *__gnuc_va_list;


/* Returns the size (on the stack) of an argument of given TYPE. */
#define __va_rounded_size(TYPE)  \
  (((sizeof (TYPE) + sizeof (int) - 1) / sizeof (int)) * sizeof (int))


/* sets the ArgumentPointer to the one past LASTARG */
#define va_start(AP, LASTARG) 						\
 (AP = ((__gnuc_va_list) __builtin_next_arg (LASTARG)))

/* returns the value of the current argument (assuming it's from TYPE)
   Side Effect: sets the ArgumentPointer to the next argument
*/
#define va_arg(AP, TYPE)						\
 (AP = (__gnuc_va_list) ((char *) (AP) + __va_rounded_size (TYPE)),	\
  *((TYPE *) (void *) ((char *) (AP) - __va_rounded_size (TYPE))))

#else
#error "Arguments System Not ported to this architecture, sorry."
#endif

typedef __gnuc_va_list va_list;
#endif /* __ARGS_H */
