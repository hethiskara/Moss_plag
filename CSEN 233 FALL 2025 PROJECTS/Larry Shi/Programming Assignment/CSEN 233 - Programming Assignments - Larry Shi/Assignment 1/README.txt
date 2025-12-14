Larry Shi
07700019497
Assignment 1
Client using customized protocol on top of UDP protocol for sending information to the server.

Compilation

Compile the server using "gcc server.c protocol.c -o server -lws2_32".
Compile the client using "gcc client.c protocol.c -o client -lws2_32".

Usage

Run the server using "server".
In a separate cli run the client using "client your_input.txt".
The client will then send the packets in your_input.txt to the server.
The server will keep running until a keyboard interrupt is input.

your_input.txt is a file containing the packets to send.
Each packet consists of three lines.
The first line is the client_id.
The second line is the sequence_number.
The third line is the payload.

Setting client_id to 113 simulates the error cases.
Setting client_id to 114 simulates a server timeout.
Setting client_id to 115 simulates when sequence_number becomes larger than MAX_SEQUENCE_NUMBER.
In this case, sequence_number becomes sequence_number % MAX_SEQUENCE_NUMBER.

Sample Output
The four error handling cases are shown in errors.png.
input.txt contains 13 sample packets.

The first six packets have no errors.
The server will have no output.
The client will output:
Sending packet n.
Received ACK for packet n.

The seventh packet has a duplicate sequence number.
The server will output:
Error Case 4: Received packet has a duplicate sequence number.
The client will output:
Error handling case 4.
Sending packet 5.
Received reject sub code 0xFFF7 for packet 5.
Error Case 4: Received packet has a duplicate sequence number.

The eighth packet is out of sequence.
The server will output:
Error Case 1: Received packet is out of sequence.
The client will output:
Error handling case 1.
Sending packet 12.
Received reject sub code 0xFFF4 for packet 12.
Error Case 1: Received packet is out of sequence.

The ninth packet has a length mismatch.
The server will output:
Error case 2: Received packet has a length mismatch.
The client will output:
Error handling case 2.
Sending packet 6.
Received reject sub code 0xFFF5 for packet 6.
Error case 2: Received packet has a length mismatch.

The tenth packet has a missing end of packet identifier.
The server will output:
Error case 3: Received packet has a missing end of packet identifier.
The client will output:
Error handling case 3.
Sending packet 6.
Received reject sub code 0xFFF6 for packet 6.
Error case 3: Received packet has a missing end of packet identifier.

The eleventh packet simulates sending a packet with sequence number 261.
The server will have no output.
The client will output:
Input sequence number: 261.
Expecting to send and receive sequence number: 6.
Sending packet 6.
Received ACK for packet 6.

The twelvth packet simulates a timeout.
The server will sleep for 9 seconds, then receive each of the packets sent by the client during the timeout and not send them back.
The server will output:
Simulating timeout. Sleeping for 9 seconds.
Done sleeping, skipping packet.
The client will output:
Testing timeout.
Sending packet 114.
Send timed out. Resending attempt 1.
Send timed out. Resending attempt 2.
Send timed out. Resending attempt 3.
Server does not respond.

The thirteenth packet is after the timeout occurs. The client will close the connection.