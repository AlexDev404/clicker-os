struct message {
  char x;
  char y;
  char z;
};

void test(msg) 
     register struct message *msg;
{
  printf("3D-point (%i, %i, %i)\n",msg->x,msg->y,msg->z);
}
#ifdef __use_builtins
void invoque(int n,char x, char y, char z) {
  void *args = __builtin_apply_args();
  __builtin_apply(test,&args,n*sizeof(int));
}
#endif

#ifdef __use_constructors
void invoque(int n,char x,char y, char z) {
  struct message m={x,y,z};
  test(&m);
}
#endif

#ifdef __use_stdargs
#include <stdarg.h>

void invoque(int n,...){
  va_list m=va_start(n);
  test(m);
}
#endif

int main() {
  invoque (3,1,2,3);
  invoque (3,10,100,1000);
}
      
