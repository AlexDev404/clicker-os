int main(int argc,char *argv[])
{
  int x;
  int dots(x) {
    if (x) {printf("."); dots(x-1); }
  }
  int sub() {
    printf("x=%i\n",x++);
    dots(x);
  }
  int sub2() {
    int subsub() {
      printf("x is now %i\n",x);
    }
    printf("main got %i arguments\n",argc);
    subsub();
  }

  x=2;
  sub();
  sub();
  sub();
  sub2();
}
	
