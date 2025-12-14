COEN 233 – Programming Assignment 1  
Client–Server Program Using a Custom Protocol Over UDP  
Author: Jesudas George

-------------------------------------------------------
1. How to Compile
-------------------------------------------------------

Open a terminal in the project folder and run:

    gcc server.c -o server
    gcc client.c -o client

Both programs must compile without errors using standard GCC on macOS/Linux.

-------------------------------------------------------
2. How to Run
-------------------------------------------------------

Step 1 — Start the server:
    
    ./server

You should see:
    Server listening on port 9001

Step 2 — Run the client in another terminal:

    ./client

The client performs two phases:

PHASE 1:
    Sends 5 correct packets (segment numbers 1–5)
    Receives 5 ACK responses from the server

PHASE 2:
    Sends 5 packets again:
        - Packet 1 → correct
        - Packet 2 → length mismatch error
        - Packet 3 → missing end-of-packet error
        - Packet 4 → duplicate packet error
        - Packet 5 → out-of-sequence packet error
    Server re
