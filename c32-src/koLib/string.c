/* -- slang -- */
#include <sys/global.h>
#include <slang.h>

symbols group("koLib.string")
     export("strcmp")
int strcmp(char *s1, char* s2)
{
  for(;*s1 && (*s1==*s2);s1++,s2++);
  return (*s1)-(*s2);
}

export("strncmp")
int strncmp(char *s1,char *s2, int n)
{
  for (;n && *s1==*s2;s1++,s2++,n--);
  return (n)?(*s1)-(*s2):0;
}

export("strcpy")
int strcpy(char *s1, char *s2)
{
  int l=strlen(s2);
  memcpy(s1,s2,l+1);

}

end
end
