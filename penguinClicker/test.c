err(int x) 
{
	asm volatile("mov %%ss,%%ecx;"
		     "lsl %%ecx,%%eax;"
		     "lea -8(%%eax),%%eax;"
		     "mov %0,(%%eax)"::"r"(x):"eax","ecx");
}

main() 
{
	err(12);
	err(200);
}