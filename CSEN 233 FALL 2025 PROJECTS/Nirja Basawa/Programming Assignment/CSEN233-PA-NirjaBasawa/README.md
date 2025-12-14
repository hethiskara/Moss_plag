README.md

Nirja Basawa
SCU ID: 07700009598

CSEN 233 Computer Networks
Programming Assignment

This project implements a UDP-based protocol between a client and server. It supports data transmission through data packets, acknowledgement (ACK) packets, error handling through REJECT packets, and access permission checks. 

Files:
- server.c -- (part 1) listens for UDP packets, validates them, prints packet fields and sends ACK/REJECT
- client.c -- (part 1) sends UDP packets to the server, waits for response, retries on timeout. simulates 4 types of errors (length mismatch, end id missing, duplicate packets, out-of-sequence packet) on second round
- packet.h -- defines packet structure and the protocol constants used by client and server
- server2.c -- (part 2) reads the database file (Verification_Database.txt), receives access request over UDP, validates request and sends response (ACCESS_OK, NOT_PAID, NOT_EXIST) based on request
- client2.c -- (part 2) builds an access request packet, sends it to server2, prints server2's response
- Verification_Database.txt -- (part 2) text file containing subscriber number, technology, and paid/unpaid status used in part 2 of assignment
- README.md

How to Compile/Run:
- Part 1
    Compile:
    - gcc -o server server.c
    - gcc -o client client.c
    Run:
    - terminal 1: ./server
    - terminal 2: ./client

- Part 2
    Compile:
    - gcc -o server2 server2.c
    - gcc -o client2 client2.c
    Run:
    - terminal 1: ./server2
    - terminal 2: ./client2