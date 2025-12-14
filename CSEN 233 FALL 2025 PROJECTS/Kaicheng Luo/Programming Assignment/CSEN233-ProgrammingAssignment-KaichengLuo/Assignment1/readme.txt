===========================================
README.txt – Assignment 1
Kaicheng Luo, 07700025177
===========================================

1. Description
-------------------------------------------
This program implements a UDP client and server using the custom
protocol defined in COEN 233 Assignment 1.

The client sends DATA packets, and the server responds with either
ACK or REJECT (with the correct subcode). The client also uses a
3-second ACK timer with up to 3 retransmissions. 

Files:
- client.c
- server.c
- protocol.h


2. How to Compile
-------------------------------------------
macOS / Linux:
    gcc client.c -o client
    gcc server.c -o server

Windows (MinGW):
    gcc client.c -lws2_32 -o client
    gcc server.c -lws2_32 -o server


3. How to Run
-------------------------------------------
Terminal 1:
    ./server

Terminal 2:
    ./client


4. Program Behavior
-------------------------------------------
Client sends:
- 5 correct packets (segments 1–5)
- Then 5 test packets:
    1 correct packet
    4 packets with errors:
        • Out-of-sequence
        • Length mismatch
        • Missing end ID
        • Duplicate segment

For each packet, the client starts a 3-second timer.
If no ACK is received, the packet is retransmitted (max 3 attempts).

Server checks in this order:
1. End-of-packet missing
2. Length mismatch
3. Duplicate
4. Out-of-sequence

If valid → send ACK  
If invalid → send REJECT with correct subcode


5. Notes
-------------------------------------------
• No input/output files are needed for Assignment 1.
• Payloads are short ASCII strings.
• Expected segment starts from 1 and increments only on valid packets.

===========================================
End of README
===========================================
