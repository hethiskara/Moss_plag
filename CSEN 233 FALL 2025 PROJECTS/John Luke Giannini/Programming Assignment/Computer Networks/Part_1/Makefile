CC      = gcc
CFLAGS  = -Wall -Wextra -O2
TARGETS = client server

# Default build (when you run just "make")
all: $(TARGETS)

# Build client
client: client.o
	$(CC) $(CFLAGS) -o client client.o

client.o: client.c protocol.h
	$(CC) $(CFLAGS) -c client.c

# Build server
server: server.o
	$(CC) $(CFLAGS) -o server server.o

server.o: server.c protocol.h
	$(CC) $(CFLAGS) -c server.c

# Clean build files
clean:
	rm -f *.o $(TARGETS)

# Convenience run targets

# Example: run the server on port 12345
run-server:
	./server 12345

# Example: run client (no arguments needed)
run-client:
	./client

.PHONY: all clean run-server run-client
