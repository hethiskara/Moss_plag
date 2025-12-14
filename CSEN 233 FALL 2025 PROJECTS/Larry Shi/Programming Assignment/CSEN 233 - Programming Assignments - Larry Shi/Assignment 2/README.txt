Larry Shi
07700019497
Assignment 2
Client using customized protocol on top of UDP protocol for requesting identification from server for access permission to the network.

Compilation

Compile the server using "gcc server.c protocol.c -o server -lws2_32".
Compile the client using "gcc client.c protocol.c -o client -lws2_32".

Usage

Run the server using "server Verification_Database.txt".
In a separate cli run the client using "client your_input.txt".
The client will then send the packets in your_input.txt to the server.
The server will keep running until a keyboard interrupt is input.

Verification_Database.txt is a file containing the verification database.
Each subscriber has a number, technology, and payment status associated with them.
Each subscriber has three lines of information.
The first line is the subscriber number.
The second line is the technology.
The third line is the payment status.

your_input.txt is a file containing the packets to send.
Each packet consists of four lines.
The first line is the client_id.
The second line is the sequence_number.
The third line is the technology.
The fourth line is the subscriber number.

Sample Output
client_input.txt contains 6 sample packets.

The first packet is for a subscriber that has access.
The server will output:
Subscriber 4085546805 is permitted access.
The client will output:
Sending packet 0.
Received response for packet 0.
0xFFFB: Subscriber 4085546805, using technology 4G, is permitted access.

The second packet is for a subscriber that has not paid.
The server will output:
Subscriber 4086668821 has not paid.
The client will output:
Sending packet 1.
Received response for packet 1.
0xFFF9: Subscriber 4086668821, using technology 3G, has not paid.

The third packet is for a subscriber whose technology does not match the technology in the database.
The server will output:
Subscriber 4086808821 does not exist.
The client will output:
Sending packet 2.
Received response for packet 2.
0xFFFA: Subscriber 4086808821, using technology 3G, does not exist.

The fourth packet is for the same subscriber, but with the correct technology.
The server will output:
Subscriber 4086808821 is permitted access.
The client will output:
Sending packet 3.
Received response for packet 3.
0xFFFB: Subscriber 4086808821, using technology 2G, is permitted access.

The fifth packet is for a subscriber whose number and technology do not exist in the database.
The server will output:
Subscriber 1 does not exist.
The client will output:
Sending packet 4.
Received response for packet 4.
0xFFFA: Subscriber 1, using technology 11G, does not exist.

The sixth packet simulates a packet being sent out of sequence.
The server will output:
Error Case 1: Received packet is out of sequence.
The client will output:
Sending packet 12.
Received reject sub code 0xFFF4 for packet 12.
Error Case 1: Received packet is out of sequence.