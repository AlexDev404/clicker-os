include ../../../makefile.$(OSTYPE)

modsources=./ioman.c ./broker.c ./polavl.c ./poltbl.c ./buffer.c
module=ioman
modcflags = -O3 -fno-builtin -I ../include $(C32TARGET)
targetdir=$(disk)
moddir=../..

modname=IO-manager
modtarget=0x200000
modtype=kernal --x-auto --x-mihdr MDEP pager2

slang-extra=-dblevel 0

include ../../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd $(apipath)/ioman.sym

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.o: exports.c
	$(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__ \
	  -fno-builtin $(C32TARGET)

$(apipath)/ioman.sym: $(toolpath)/misc/mkapi.pl exports.c
	perl $(toolpath)/misc/mkapi.pl ioman $(apipath)/ioman.sym exports.c

exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__


clean: modclean
	@ $(clean_backup)