%.o: %.c
	gcc -c -o $@ $< -g -Wall

all: alink.exe

alink.o combine.o util.o output.o objload.o coff.o cofflib.o : alink.h

alink.exe: alink.o combine.o util.o output.o objload.o coff.o cofflib.o
	gcc -o $@ $^ -g -Wall
