CC = gcc
CFLAGS = -I include -Wall

.PHONY: all clean

all: server1 client1 server2 client2

server1: server1.c include/protocol.h
	$(CC) $(CFLAGS) -o server1 server1.c

client1: client1.c include/protocol.h
	$(CC) $(CFLAGS) -o client1 client1.c

# Assignment 2 targets
server2: server2.c include/protocol.h
	$(CC) $(CFLAGS) -o server2 server2.c

client2: client2.c include/protocol.h
	$(CC) $(CFLAGS) -o client2 client2.c
 
# Optional high-level aliases
assignment1: server1 client1
assignment2: server2 client2

clean:
	rm -f server1 client1 server2 client2
