/* -- slang -- */
#include <sys/global.h>
#include <slang.h>
/* compare method for numeric keys */

symbols
group("koLib.compare")
     export("int")
int setIntCompare(void* key1, void* key2)
{
  return (*(int*)key1) - (*(int*)key2);
}
export("word")
int setWordCompare(void* key1, void* key2)
{
  return (*(word*)key1) - (*(word*)key2);
}
export("byte")
int setByteCompare(void* key1, void* key2)
{
  return (*(byte*)key1) - (*(byte*)key2);
}





/* compare method for "regular" strings */
export("string")
int setStrCompare(void* key1, void* key2)
{
  char *c1,*c2;
  for (c1=(char*) key1,c2=(char*) key2;*c1 && *c1==*c2;c1++,c2++);
  return (*c1)-(*c2);
}

end
end
