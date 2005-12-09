del dosbin/*.o
clear
echo Building Project...
echo ===================
echo o Compiling Debug Module
gcc -c -I head -o dosbin/debug.o misc/debug.c -Ig:\djgpp\include

echo o Compiling Command Line PreProcessor
gcc -c -I head -o dosbin/clp.o misc/clp.c -Ig:\djgpp\include

echo o Compiling Coff 2 SFS
gcc -c -I head -o dosbin/coff2sfs.o cofmaker/coff2sfs.c -Ig:\djgpp\include
echo Done.

