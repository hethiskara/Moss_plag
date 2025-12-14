===========================================
README.txt – Assignment 2
Kaicheng Luo, 07700025177
===========================================

1. Description
-------------------------------------------
This program implements a UDP client and server for the
"Access Permission" protocol defined in COEN 233 Assignment 2.

The client sends access permission request packets. The server
checks the subscriber number, technology, and payment status
from "Verification_Database.txt" and responds with:

- Access_OK
- Not_paid
- Not_exist

A 3-second ACK timer with up to 3 retries is used, as required.


2. Files
-------------------------------------------
client.c
server.c
protocol.h
Verification_Database.txt
README.txt


3. How to Compile
-------------------------------------------
macOS / Linux:
    gcc client.c -o client
    gcc server.c -o server

Windows (MinGW):
    gcc client.c -lws2_32 -o client
    gcc server.c -lws2_32 -o server


4. How to Run
-------------------------------------------
1) Make sure "Verification_Database.txt" is in the same folder.

2) Open two terminals.

Terminal 1 (server):
    ./server

Terminal 2 (client):
    ./client


5. Program Behavior
-------------------------------------------
Server:
- At startup, reads "Verification_Database.txt" into memory.
- For each received request:
    * If subscriber exists AND technology matches:
        - paid = 1  → send Access_OK
        - paid = 0  → send Not_paid
    * If subscriber exists BUT technology mismatch:
        - send Not_exist
    * If subscriber does not exist:
        - send Not_exist

Client:
- Sends 4 test requests:
    1) Existing number, paid = 1       → expect Access_OK
    2) Existing number, paid = 0       → expect Not_paid
    3) Existing number, wrong tech     → expect Not_exist
    4) Non-existing number             → expect Not_exist

- For each request, the client:
    * Starts a 3-second timer (using select()).
    * Retransmits up to 3 times on timeout.
    * Prints "Server does not respond" if all retries fail.


6. Verification_Database.txt Format
-------------------------------------------
Each line: <subscriber> <tech> <paid>

Example:
    408-554-6805 04 1   (paid)
    408-666-8821 03 0   (not paid)
    408-680-8821 02 1   (paid)

===========================================
End of README
===========================================
