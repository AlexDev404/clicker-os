#include <machine.h>
#include <stdio.h>

testint(int i)
{
  int x,y,z;
  x=i;
  z=++x;
  y=++z;
  printf("x@%x, y@%x, z@%x\n",&x,&y,&z);
  return y;
}

teststruct()
{
  struct point {
    int x,y,z,u,v;
  } p;
  
  p=(struct point){1,2,3,4,5};
  p.x=1;
  p.y=++p.x;
  p.z=++p.y;
  p.u=6;/*p.w=15;p.t=22;*/
  return p.z;
}



main()
{

#ifdef STACK_PER_REGNUM
  printf("STACK_PER_REGNUM = %i\n",STACK_PER_REGNUM);
#else
  printf("STACK_PER_REGNUM undefined\n");
#endif
#ifdef FRAME_PER_REGNUM
  printf("FRAME_PER_REGNUM = %i\n",FRAME_PER_REGNUM);
#else
  printf("FRAME_PER_REGNUM undefined\n");
#endif
#ifdef MAX_REGS_PER_ADDRESS
  printf("MAX_REGS_PER_ADDRESS = %i\n",MAX_REGS_PER_ADDRESS);
#else
  printf("MAX_REGS_PER_ADDRESS undefined\n");
#endif
#ifdef STACK_GROWS_DOWNWARD
  printf("stack grows downward\n");
#endif 

}
