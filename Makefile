CC = gcc
CFLAGS = -Wall -Wextra -g
OBJ_1 = test_hash.o hashmap.o
OBJ_2 = test_memory.o hashmap.o memory.o
OBJ_3 = test_parser.o hashmap.o parser.o memory.o
OBJ_4 = test_cpu.o cpu.o memory.o hashmap.o parser.o
MAIN  = main.o cpu.o memory.o hashmap.o parser.o

all: hash memo pars cput main

hash: $(OBJ_1)
	$(CC) -o hash $(OBJ_1)

pars: $(OBJ_3)
	$(CC) -o pars $(OBJ_3)

memo: $(OBJ_2)
	$(CC) -o memo $(OBJ_2)

cput: $(OBJ_4)
	$(CC) -o cput $(OBJ_4)

main: $(MAIN)
	$(CC) -o main $(MAIN)

test_hash.o: test_hash.c hashmap.h
	$(CC) $(CFLAGS) -c test_hash.c

test_memo.o: test_memo.c hashmap.h memory.h
	$(CC) $(CFLAGS) -c test_memo.c

test_parse.o: test_parse.c parser.h hashmap.h memory.h
	$(CC) $(CFLAGS) -c test_parse.c

test_cpu.o: test_cpu.c hashmap.h memory.h
	$(CC) $(CFLAGS) -c test_cpu.c

hashmap1.o: hashmap.c hashmap.h
	$(CC) $(CFLAGS) -c hashmap.c

memory2.o: memory.c memory.h
	$(CC) $(CFLAGS) -c memory.c

parser3.o: parser3.c parser.h hashmap.h memory.h
	$(CC) $(CFLAGS) -c parser.c

cpu.o: cpu.c cpu.h memory.h hashmap.h parser.h
	$(CC) $(CFLAGS) -c cpu.c

main.o: main.c cpu.h memory.h hashmap.h parser.h
	$(CC) $(CFLAGS) -c main.c

clean:
	rm -f *.o hash memo pars cput main
