include ../config.$(OSTYPE)

%.o: %.c
	$(CC) -c -o $@ $< -g -Wall

all: alink.exe

alink.o combine.o util.o output.o objload.o coff.o cofflib.o : alink.h

alink.exe: alink.o combine.o util.o output.o objload.o coff.o cofflib.o
	$(CC) -o $@ $^ -g -Wall

clean: 
	-$(RM) alink.exe $(NOERROR)
	-$(cleanbackup)