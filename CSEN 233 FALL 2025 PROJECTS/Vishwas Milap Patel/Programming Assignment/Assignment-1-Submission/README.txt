COEN 233 Programming Assignment 1
Custom UDP Protocol Implementation

==========================================
COMPILATION INSTRUCTIONS
==========================================

To compile the project, use the Makefile:

    make

This will compile both the client and server executables:
- client: The UDP client program
- server: The UDP server program

Alternatively, you can compile manually:

    gcc client.c utils.c -o client
    gcc server.c utils.c -o server

==========================================
HOW TO RUN
==========================================

1. Open two terminal windows.

2. In the first terminal, start the server:
   
   ./server
   
   The server will display:
   "Server running on port 8080..."

3. In the second terminal, run the client:
   
   ./client
   
   The client will:
   - Send the first batch of 5 packets (all correct)
   - Send the second batch of 5 packets (1 correct, 4 with errors)
   - Display ACK/REJECT messages and timeout errors

4. Observe the output in both terminals:
   - Server terminal: Shows received packets and error messages
   - Client terminal: Shows ACK/REJECT responses and timeout messages

5. To stop the programs:
   - Press Ctrl+C in both terminals

==========================================
PROTOCOL SPECIFICATIONS
==========================================

Start of Packet identifier: 0XFFFF
End of Packet identifier: 0XFFFF
Client ID: Maximum 0XFF (255 Decimal)
Length: Maximum 0XFF (255 Decimal)

Packet Types:
- DATA: 0XFFF1
- ACK (Acknowledge): 0XFFF2
- REJECT: 0XFFF3

Reject Subcodes:
- REJECT out of sequence: 0XFFF4
- REJECT length mismatch: 0XFFF5
- REJECT End of packet missing: 0XFFF6
- REJECT Duplicate packet: 0XFFF7

==========================================
PROGRAM BEHAVIOR
==========================================

First Batch:
- Client sends 5 packets (sequence numbers 1-5)
- All packets are correct
- Server sends 5 ACKs

Second Batch:
- Client sends 5 packets (sequence numbers 6-10)
- Packet 6: Correct (ACK expected)
- Packet 7: Out of sequence error (REJECT 0XFFF4)
- Packet 8: Length mismatch error (REJECT 0XFFF5)
- Packet 9: Missing end of packet error (REJECT 0XFFF6)
- Packet 10: Duplicate packet error (REJECT 0XFFF7)

Error Handling:
- Client uses a 3-second ACK timer
- If ACK not received within 3 seconds, packet is retransmitted
- Maximum 3 retries per packet
- If no ACK after 3 retries, displays "Server does not respond"



==========================================

