# -*- makefile -*-
# include this file to be able to fast-compile kernel modules
#expects :
# $(modsources) = the source files to be compiled.
# $(modothers) = some other binary files that must be joined while linking.
# $(module) = the basename of the output file to be generated 
#             mustn't conflict with any of $(modsources)
# $(modtype) = the type of module to be generated (kernal, system, intermediate
#		or endlevel)
# $(modname) = the module name
# $(modtarget) = the default target address for the module 
# $(targetdir) = the path for final generated file.
# $(moddir) = the path to src/mods

slangsources=$(shell $(slangfilter) $(modsources))
deps=$(modsources:.c=.d)
cflags=$(modcflags) -I $(moddir)/../head/ -I $(moddir)/../core/head/
rulebody=$(moddir)/rule.mak
bin=.


$(targetdir)/$(module).kmd: $(module).mo $(modmaker)
	@ echo 'converting with $(modmaker)'
	@ $(modmaker) --mode $(modtype) -i $< -o $@ --name $(modname) -t $(modtarget) $(moddebug)

# -n	no page-alignment.
# -r	relocatable output (needed for modmaker)
# -d	assign space to COMMON symbols despite RELOCATABLE output

$(module).mo: $(moddir)/module.ld $(patsubst %.c,%.o,$(modsources)) $(modothers) exports.o
	@ echo 'mod-linking ...'
	@ $(coffrenamer) exports.o -dblevel 0
	@ ld -T $(moddir)/module.ld -o $@ -n -r \
	$(patsubst %.c,%.o,$(modsources)) $(modothers) \
	 -Map $(module).map -d


exports.c: $(slangsources) $(slang)
	@ echo 'slang analyzing'
	$(slang) $(patsubst %.c,-i %.c,$(slangsources)) -o exports.c -m $(slang-extra)

%.d:	%.c
	@echo 'dependencies for $< . . .'
	@$(cc) -M $< $(cflags)\
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags)\
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@

-include $(deps)


%.o: %.c $(moddir)/../head
	@ echo 'compiling $< ... '
	@ gcc $< -c $(cflags)

modclean:
	@ -$(rm) *.o
	@ -$(rm) *.mo
	@ -$(rm) *.d
	@ -$(rm) a.out
	@ -$(rm) exports.c
	@ -$(rm) *.map
