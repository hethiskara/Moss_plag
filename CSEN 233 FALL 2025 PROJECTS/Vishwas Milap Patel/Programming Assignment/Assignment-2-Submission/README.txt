COEN 233 Programming Assignment 2
Access Permission Request System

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

To clean compiled files:

    make clean

==========================================
HOW TO RUN
==========================================

1. Open two terminal windows.

2. In the first terminal, start the server:
   
   ./server
   
   The server will:
   - Load the Verification_Database.txt file
   - Display "Server running on port 8080..."
   - Wait for access permission requests

3. In the second terminal, run the client:
   
   ./client
   
   The client will:
   - Send multiple access permission requests
   - Display responses from the server
   - Use ack_timer (3 seconds) with retry mechanism

4. Observe the output in both terminals:
   - Server terminal: Shows received requests and verification results
   - Client terminal: Shows access permission responses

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
- Access Permission Request: 0XFFF8
- Not Paid: 0XFFF9
- Not Exist: 0XFFFA
- Access OK: 0XFFFB

Technology Codes:
- 2G: 0x02
- 3G: 0x03
- 4G: 0x04
- 5G: 0x05

Subscriber Number: Maximum 0xFFFFFFFF (4294967295 Decimal)
Stored as 5 bytes in packet format

==========================================
PROGRAM BEHAVIOR
==========================================

Access Permission Request Packet Format:
Bytes: 2 + 1 + 2 + 1 + 1 + 1 + 5 + 2 + payload
- Start ID (2 bytes)
- Client ID (1 byte)
- Acc_Per (2 bytes: 0XFFF8)
- Segment No (1 byte)
- Length (1 byte)
- Technology (1 byte)
- Subscriber No (5 bytes)
- End ID (2 bytes)
- Payload (variable)

Response Packet Format:
Same structure as request, but type field is:
- 0XFFF9 (Not Paid)
- 0XFFFA (Not Exist)
- 0XFFFB (Access OK)

Server Verification:
1. Reads Verification_Database.txt on startup
2. For each request, checks:
   - Subscriber number exists in database
   - Technology matches
   - Payment status (paid = 1, not paid = 0)
3. Responds with appropriate message:
   - NOT_EXIST: Subscriber not found OR technology mismatch
   - NOT_PAID: Subscriber found but payment status = 0
   - ACC_OK: Subscriber found, technology matches, payment status = 1

Client Behavior:
- Sends access permission requests
- Uses ack_timer (3 seconds timeout)
- Retries up to 3 times if no response
- Displays "Server does not respond" if no response after 3 retries

==========================================
VERIFICATION DATABASE
==========================================

The server reads Verification_Database.txt with format:
Subscriber Number Technology Paid

Example:
408-554-6805 04 1
408-666-8821 03 0
408-680-8821 02 1

Where:
- Subscriber Number: Format XXX-XXX-XXXX
- Technology: 02 (2G), 03 (3G), 04 (4G), 05 (5G)
- Paid: 1 (paid) or 0 (not paid)

==========================================
TEST CASES
==========================================

The client includes test cases:
1. 408-554-6805, 4G - Should be ACC_OK (paid)
2. 408-666-8821, 3G - Should be NOT_PAID (not paid)
3. 408-680-8821, 2G - Should be ACC_OK (paid)
4. 408-999-9999, 5G - Should be NOT_EXIST (not in database)
5. 408-554-6805, 5G - Should be NOT_EXIST (technology mismatch)



==========================================

