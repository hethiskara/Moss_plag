# Makefile for Assignment 2

CC = gcc
CFLAGS = -Wall

all: server client

server: server.c packet.h
	$(CC) $(CFLAGS) server.c -o server

client: client.c packet.h
	$(CC) $(CFLAGS) client.c -o client

clean:
	rm -f server client *.o
run: 
	./server -file "Verification_Database.txt"