# ---- Clicker 32 ----
# This file determine most parameter for compiling Clicker on a given
# machine. For more parameter or for simulation-compiling (i.e. under
# linux, you may need to change src/makefile.xxx where xxx is the
# content of your environment variable $OSTYPE.
#
# For a general MS-DOS compiling, just use SET OSTYPE=DOS in your
# autoexec.bat and prepare your DJGPP environment.
# gnu tools (gcc, ld ...) will be assumed to be in your PATH.

cc=gcc
ld=ld

# assembler used. I suggest nasm 0.98 - patched to support INCLUDEs
asm=e:/ftp/temp/nasm/src/nasm.exe

# you'll also need a DOS linker. if you don't own TLINK, try to find
# another one :-|
doslink=tlink

# where is PKZIP?
zip=pkzip



# main pathes:
# where did you put the sources ??
srcpath=f:/c32nasm

# where did you put the tools (slang, modmaker ...)
toolpath=f:/c32misc
