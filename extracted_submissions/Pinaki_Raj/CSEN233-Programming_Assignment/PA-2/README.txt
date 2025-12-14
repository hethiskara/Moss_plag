//Pinaki Raj
//scu id:07700025857

Compile and Run Steps here:
1. Compile Server and Client: To compile the server and client programs, open a terminal in the project directory. Run the following commands:

gcc -c client.c -o client.o
gcc -c server.c -o server.o
gcc client.o -o client
gcc server.o -o server

after this it will be generating the executable files named Server and Client.

********************************************************************************************************************************************

2. Run the Server - Server has to be started before running the client. Open a terminal and run:
./server
The server will start listening on port 8080 for incoming UDP requests from clients and load subscriber data from Verification_Database.txt.

********************************************************************************************************************************************

3. Run the Client: After starting the server, you please open another terminal and then, run the client program:
./client
Then select the test case you want to test.
The client automatically reads requests from input.txt in this directory, so edit that file to change the subscriber/technology combinations before running.

********************************************************************************************************************************************

4. Test Different Scenarios by updating input.txt
The server will be Handling ACCESS_OK, NOT_PAID, and NOT_EXIST responses.
Successful access for paid subscribers.
Subscriber not in database.
Subscriber with unpaid status.
Subscriber with mismatched technology.
