# Assignment 1 - Custom UDP Protocol (COEN 233)

This repository contains a simple UDP client and server that implement a custom
protocol described in the assignment. The server validates DATA packets and
sends ACK or REJECT responses. The client sends 5 correct packets then 5 packets
with injected errors to demonstrate the server's reject handling. The client
implements a 3-second ack timer and retransmits up to 3 times.

Files:
- `src/server.c` - UDP server
- `src/client.c` - UDP client

Build:

Compile both programs with:

    gcc -o server src/server.c
    gcc -o client src/client.c

Run server (example):

    ./server 9000

Run client (example):

    ./client 127.0.0.1 9000 10

The client will:
- Send 5 correct DATA packets (segments 1..5), waiting for ACKs.
- Send 5 packets in phase 2 where packet types include out-of-sequence, length mismatch,
  missing end identifier, and a duplicate packet. The server will respond with
  appropriate REJECT messages.

Notes and testing:
- Console logs indicate ACKs, REJECTs and timeout/retransmit events.
- For the assignment's screenshot requirement, run the client against the server
  and capture the terminal output as PNG/PDF.
