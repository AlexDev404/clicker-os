#include <koLib/sets.h>
#include <koLib/cursor.h>

struct item { 
  struct kdsBinding bind;     
  char **curr;   
};


void *acMove(setcursor_object *obj, setMove move);
setcursor_object *acNew(char **array);
