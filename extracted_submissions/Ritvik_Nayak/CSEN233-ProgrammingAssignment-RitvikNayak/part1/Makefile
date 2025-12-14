all: client server

client: client.c
	$(CC) $(CFLAGS) $(CPPFLAGS) client.c -o client

server: server.c
	$(CC) $(CFLAGS) $(CPPFLAGS) server.c -o server

clean:
	rm server client
