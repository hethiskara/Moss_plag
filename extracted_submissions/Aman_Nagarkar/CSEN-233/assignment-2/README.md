# Assignment 2 — Custom UDP Protocol (second part)

This folder contains a small UDP client/server pair that implement the second
part of the Programming Assignment for COEN 233. The purpose of this code is to
exercise the server's error-detection and REJECT responses.

Files
- `src/server-2.c` — UDP server that validates DATA packets and replies with
  ACK or REJECT (subcodes include out-of-sequence, length mismatch, end missing,
  duplicate).
- `src/client-2.c` — UDP client that sends five packets where one is correct and
  four contain injected errors (out-of-sequence, length mismatch, missing end,
  duplicate). The client implements a 3-second ACK timer and retries up to 3
  times per packet.

Build

From the repository root you can build both assignments with the top-level
Makefile. To build only assignment-2 binaries:

    make assn2

This will create `assignment-2/bin/server-2` and `assignment-2/bin/client-2`.

Run (quick demo)

Start the server and run the client (demo uses localhost and default port 8080):

    make run-assn2 PORT=8080 CID=10

Or run manually from the assignment-2 directory:

    ./bin/server-2 8080
    ./bin/client-2 127.0.0.1 8080 10

What the client does
- Sends 5 packets (segments 1..5). For this assignment-2 demo the packets are:
  1. Segment 1 — correct
  2. Segment 2 — out-of-sequence (client intentionally sends wrong seg no)
  3. Segment 3 — length mismatch (length field != actual payload length)
  4. Segment 4 — missing END identifier (end marker omitted)
  5. Segment 5 — duplicate (client sends segment 5 twice to trigger duplicate)

The client waits for ACK or REJECT for each packet. If no ACK/REJECT arrives
within 3 seconds the client retransmits up to 3 times and then prints
"Server does not respond".