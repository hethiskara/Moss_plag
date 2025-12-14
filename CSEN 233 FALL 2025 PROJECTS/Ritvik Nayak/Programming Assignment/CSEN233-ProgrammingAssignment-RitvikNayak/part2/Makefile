all: client server

client: msg.o client.o
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@

server: msg.o server.o
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@

%.o: %.c
	$(CC) -c $(CFLAGS) $(CPPFLAGS) $< -o $@

clean:
	rm server client *.o
