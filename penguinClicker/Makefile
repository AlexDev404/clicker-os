CC=gcc
cflags=-I ../src/head/ /home/pype/work/tools/debug/debug.o \
	/home/pype/work/tools/debug/debuglib.o $(bin)/setAvl.o\
	$(bin)/kalloc.o $(bin)/cellman.o $(bin)/krefs.o $(bin)/saCursor.o\
	code32a.o memobj.o

CFLAGS=-I ../src/head/ -I ../src/core/head/ -c -g

bin=../bin
head=../src/head

CommonObjs=/home/pype/work/tools/debug/debug.o /home/pype/work/tools/debug/debuglib.o\
	 code32a.o memobj.o clicker.o list.o unixDisplay.o lowlevel.o 
NamingObjs=$(bin)/setBtree.o $(bin)/sbCursor.o $(bin)/naming.o $(bin)/vsets.o
KdsObjs=$(bin)/objects.o $(bin)/service.o $(bin)/interfce.o $(bin)/exports.o $(bin)/services.o $(bin)/modules.o $(bin)/interner.o $(bin)/errlog.o

PagingObjs=$(bin)/paging.o memmap.o
all: btreetest
 #btreetest avltest kdstest #celltest kalloctest krefstest

avltest: avltest.c $(bin)/*.o $(head)/sys/*.h $(head)/koLib/*.h
	@echo "making AVL test"
#	@$(CC) -o $@ $(cflags) $< 

kdstest: kdstest.c $(bin)/*.o $(head)/sys/*.h $(head)/koLib/*.h
	@echo "making KDS test"
	@$(CC) -o $@ -I $(head)/  $< $(CommonObjs) $(NamingObjs) -g

kdstest2: kdstest2.c $(bin)/*.o $(head)/sys/*.h $(head)/koLib/*.h\
	  kdsPolicy.c bigBen.o server2.o bugBen.o $(CommonObjs) Makefile
	@echo "making KDS test (servers/services)"
	@$(CC) -o $@ -I $(head)/ $< $(CommonObjs) $(NamingObjs) $(KdsObjs) bigBen.o server2.o bugBen.o -g

kdstest3: kdstest3.c $(bin)/*.o $(head)/sys/*.h $(head)/koLib/*.h $(CommonObjs) Makefile
	@echo "making KDS test (modInit)"
	@$(CC) -o $@ -I $(head)/ $< $(CommonObjs) $(NamingObjs) $(KdsObjs)\
	 -g -Xlinker -Map -Xlinker kdstest3.map

kdstest4: kdstest4.c $(bin)/*.o $(head)/sys/*.h $(head)/koLib/*.h $(CommonObjs) Makefile
	@echo "making KDS test (modLoad)"
	@$(CC) -o $@ -I $(head)/ $< $(CommonObjs) $(NamingObjs) $(KdsObjs)\
	 -g -Xlinker -Map -Xlinker kdstest4.map

btreetest: btreetest.c $(bin)/*.o $(head)/sys/*.h $(head)/koLib/*.h\
	 $(CommonObjs) 
	@ echo "making BTREE test"
	$(CC) -o $@ -I $(head)/ /home/pype/work/tools/debug/debug.o /home/pype/work/tools/debug/debuglib.o code32a.o memobj.o $< $(bin)/setBtree.o $(bin)/sbCursor.o clicker.o list.o -g 


#pgtest: pgtest.c $(bin)/*.o $(head)/sys/*.h $(head)/koLib/*.h $(CommonObjs) $(PagingObjs) Makefile
#	@echo "making Paging test"
#	@$(CC) -o $@ -I $(head)/ $< $(CommonObjs) $(PagingObjs)\
#	 -g -Xlinker -Map -Xlinker pgtest.map

#%.o: %.c

#memobj.o: memobj.ccode32a.o: code32a.cserver2.o: server2.cbigBen.o: bigBen.cbugBen.o: bugBen.cunixDisplay.o: unixDisplay.cclicker.o: clicker.cmemmap.o: memmap.c
#	@$(CC) -c -o $@ -I $(head)/ $< -g	

list.o: list.c
#	@$(CC) -c -o $@ -I $(head)/ $< -g


clean:
	-$(RM) *~ 2>/dev/null
	-$(RM) *.o 2>/dev/null