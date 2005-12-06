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


#ifdef __IA32__
/* Intel IA32 specific implementation */
/* we might need these here for gcc-generated calls to memcpy functions
 */

/*! copies N bytes of SRC to DEST (please, no overlap) */
void* memcpy(void* dest,const void* src, size_t n)
{
  asm volatile ("cld;rep;movsb":"=D"(dest),"=S"(src),"=c"(n)
		:"0"(dest),"1"(src),"2"(n):"memory");
  //  asm volatile ("": : :"%ecx","%edi","%esi","memory");
  return dest;
}

/*! sets N bytes of DEST to character C */
void* memset(void* dest,int c,int n)
{
  asm volatile("cld;rep;stosb":"=D"(dest),"=c"(n)
	       :"0"(dest),"1"(n),"a"(c)
	       :"memory");
  return dest;
  //  asm volatile("": : :"%edi","%ecx","memory");
}
#endif
