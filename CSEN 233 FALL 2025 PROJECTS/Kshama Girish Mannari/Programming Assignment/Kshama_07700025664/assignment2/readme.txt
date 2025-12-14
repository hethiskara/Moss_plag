Kshama Girish Mannari
SCU ID: 07700025664

1. Compile the Code in VS Code Terminal Open two VS Code terminal for server and client:
Terminal → New Terminal
Run these commands:
Compile the server with the following command:
gcc server.c -o server
Compile the client with the following command:
gcc client.c -o client

2. Run the Server
In the same project folder terminal, run with the following command:
./server 5000
Keep this terminal window open.
The server must run before running the client.
Run the Client (in a second terminal)
Run the client with the following command::
./client 127.0.0.1 5000 7 4085546805 04 
Run the client for different cases of subscriber number, technology like in the verification database.txt file to observe different output values.

Ex:
./client 127.0.0.1 5000 7 4086668821 03 0
./client 127.0.0.1 5000 7 4086808821 02 1

3. Run the client without running the server to check the working of ack timer.
The client waits 3 seconds for the server’s response.
If the server does not respond within the timeout, the client prints an error and retries. There are three attempts allowed and then the client prints a message, closes the socket, and exits
