CC     = gcc
CFLAGS = -Wall -Wextra -O2

all: client2 server2

client2: client2.o
	$(CC) $(CFLAGS) -o client2 client2.o

server2: server2.o
	$(CC) $(CFLAGS) -o server2 server2.o

client2.o: client2.c protocol2.h
	$(CC) $(CFLAGS) -c client2.c

server2.o: server2.c protocol2.h
	$(CC) $(CFLAGS) -c server2.c

clean:
	rm -f client2 server2 *.o
