CC = gcc
CFLAGS = -Wall -Werror -pthread
LDFLAGS = -lreadline -pthread

all: biceps

biceps: biceps.o gescom.o creme.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

memory-leak: CFLAGS += -g -O0
memory-leak: biceps-memory-leaks

biceps-memory-leaks: biceps.o gescom.o creme.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f *.o biceps biceps-memory-leaks