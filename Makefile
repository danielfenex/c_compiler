CC = cc
CFLAGS = -Wall -Wextra -std=c99 -pedantic -g

all: cc

cc: main.o lexer.o parser.o codegen.o
	$(CC) main.o lexer.o parser.o codegen.o -o cc

main.o: main.c lexer.h parser.h codegen.h
	$(CC) $(CFLAGS) -c main.c -o main.o

lexer.o: lexer.c lexer.h
	$(CC) $(CFLAGS) -c lexer.c -o lexer.o

parser.o: parser.c parser.h lexer.h
	$(CC) $(CFLAGS) -c parser.c -o parser.o

codegen.o: codegen.c codegen.h parser.h lexer.h
	$(CC) $(CFLAGS) -c codegen.c -o codegen.o

clean:
	rm -f main.o lexer.o parser.o codegen.o cc out.s out.o a.out

.PHONY: all clean
