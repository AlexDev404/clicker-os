#define __STRING_C__
#include <sys/global.h>
@plugin "symbols.pl"

group "koLib.string" {
     
  int export("strcmp") strcmp(char *s1, char* s2)
    {
      for(;*s1 && (*s1==*s2);s1++,s2++);
      return (*s1)-(*s2);
    }
  
  
  int export("strncmp") strncmp(char *s1,char *s2, int n)
    {
      for (;n && *s1==*s2;s1++,s2++,n--);
      return (n)?(*s1)-(*s2):0;
    }
  
  char* export("strcpy") strcpy(char *s1, char *s2)
    {
      int l=strlen(s2);
      memcpy(s1,s2,l+1);
      return s1;
    }
  
}
