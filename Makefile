CFLAGS= -g -Iinclude -std=c11 -Wall -Wextra -pedantic -D_XOPEN_SOURCE=700

.PHONY: all run clean

all: myshell

build/main.o: src/main.c include/Shell.h
	mkdir -p build
	cc $(CFLAGS) -c src/main.c -o build/main.o

build/StringVector.o: src/StringVector.c include/StringVector.h
	mkdir -p build
	cc $(CFLAGS) -c src/StringVector.c -o build/StringVector.o

build/Shell.o: src/Shell.c include/Shell.h include/StringVector.h
	mkdir -p build
	cc $(CFLAGS) -c src/Shell.c -o build/Shell.o

myshell: build/main.o build/StringVector.o build/Shell.o
	cc $(CFLAGS) build/main.o build/StringVector.o build/Shell.o -o myshell

run: myshell
	./myshell

clean:
	rm -rf build myshell
