document=einstein
CFLAGS=-g

all: $(document)-module.html $(document)-module.gif




%.html : doc2html %.map 
	./doc2html >$@


%.cdc: %.nfo
	cat $< | preflt >$@

doc2html: doc2html.o $(document).o doc2c.h
	gcc -g doc2html.o $(document).o -o$@

%.c: %.cdc doc2c.h
	gcc -include doc2c.h -E -P -xc $< >$@

%-module.dot: %.cdc nasmflt doclang.ash
	nasm -pdoclang.ash -e $< | nasmflt >$@

%.gif: %.dot
	dot $< -Tgif >$@

%.map: %.dot
	dot $< -Timap | grep -v "\#.*" >$@

clean:
	@-rm $(document)*.html 2>/dev/null
	@-rm $(document)-module.* 2>/dev/null
	@-rm *.o 2>/dev/null
	@-rm *~ 2>/dev/null