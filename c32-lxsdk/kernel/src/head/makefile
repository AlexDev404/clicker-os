#makefile for src/head 
#-------------------------------------------
include ../makefile.$(OSTYPE)
d2u=dos2unix

clean:
	@-$(clean_backup)
	@-cd sys ; $(clean_backup)
	@-cd mem ; $(clean_backup)
	@-cd koLib ; $(clean_backup)
	@-cd x86 ; $(clean_backup)
	@-cd file ; $(clean_backup)

all:
	@$(MAKE) -C core
	@$(MAKE) -C kernel
	@$(MAKE) -C koLib