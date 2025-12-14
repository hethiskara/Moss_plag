Name: Diola Chryselle Dsouza
SCU ID: 07700024957


Instructions to compile and run source code:
1. To compile the server and client programs, run the below commands in a terminal.
gcc -std=c11 -Wall -O2 -o server server.c
gcc -std=c11 -Wall -O2 -o client client.c

2. Open a new terminal and start the server using ./server command.
The server starts listening on assigned port to all incoming UDP requests from clients.

3. Open another terminal and run the client program using ./client command.