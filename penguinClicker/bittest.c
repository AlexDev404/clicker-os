#include <sys/global.h>
#include <koLib/bitfield.h>

dword a[]={0xfedcba98,0x76543210};

int main() 
{
  int i;
  setGet1Bit(a,15);
  for (i=0;i<64;i++)
    printf("%i",setGet1Bit(a,i));
  printf("\n");
}
