# make file for tools.
CC=gcc
CFLAGS= -I ../head -I ../head/shared
DEBUG=
RUNTIMEDEBUG=-dbmask 0
LDFLAGS=
BASEGRAM=../gram/all
TESTGRAM=../test/tst
OTHERGRAMFILES=../gram/*.grm ../gram/*.aux
TESTSPECIAL=../test/special.c
SPECIAL=../gram/special.c
BINDIR=../bin
HEADERS=../head/shared/*.h ../head/global.h
OBJECTS=../bin/init.o ../bin/names.o ../bin/rulez.o \
	../bin/srtbuild.o ../bin/sub.o

RM=rm

# build tools and apply them to "normal" datas
all: tools data out/sr.c
	@ echo '* tools.all: done'

# apply tools to test datas
test:
	@ echo '* tools.test'
	@ echo '  analyzing grammar ...'
	./buildsr -g $(TESTGRAM) -h $(RUNTIMEDEBUG)
	@ cd semp ; $(MAKE) test
	@ cd lex ; $(MAKE) test
#	@ cp $(TESTSPECIAL) out/special.c

# apply tools to "normal" datas
data: out/sr.c 
	@ echo '* tools.data'
	@ cd semp ; $(MAKE) data
	@ cd lex ; $(MAKE) data
#	@ cp $(SPECIAL) out/special.c

out/sr.c: $(BASEGRAM).grm $(BASEGRAM).aux $(OTHERGRAMFILES)
	@ echo '  analysing grammar ...'
	@ ./buildsr -g $(BASEGRAM) -h $(RUNTIMEDEBUG)
tools: _tools buildsr
	@ echo '* tools.tools'

buildsr:
	@ echo '  linking ...'
	@$(CC) -o buildsr bin/*.o bin/shared/*.o

_tools: 

	@ $(MAKE) -C misc all
	@ $(MAKE) -C srtb all
	@ $(MAKE) -C semp tools
	@ $(MAKE) -C lex tools

$(BINDIR)/%.o: %.c $(HEADERS)
	@ echo "  Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $(BINDIR)/$@ $<

clean:
	@ echo '* tools.clean' 
	@ echo '  Cleaning object files ...'
	@ -$(RM) *.o 2>/dev/null
	@ -$(RM) bin/*.o 2>/dev/null
	@ -$(RM) bin/shared/*.o 2>/dev/null
	@ -$(RM) buildsr 2>/dev/null
	@ -$(RM) *.html 2>/dev/null
	@ echo '  Cleaning backup files...'
	@ -$(RM) *~ 2>/dev/null
	@cd misc ; $(MAKE) clean
	@cd srtb ; $(MAKE) clean
	@cd head ; $(MAKE) clean
	@cd semp ; $(MAKE) clean
	@cd lex  ; $(MAKE) clean
	@echo '* tools.clean: Done.'