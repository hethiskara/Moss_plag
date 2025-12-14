How to Compile and Run 

Requires Linux Environment.

1. Build executables

Open a terminal in this folder and run:
    make
This creates to executables:
    client
    server

Start server in Terminal 1

1. choose a port between 1025-65535
    - ports below 1025 are priviledge ports
    - port number above 65535 cannot be represented in a 16-bit UDP header

    In Part_1 directory:
        run : 
        make
        ./server 12345

    Output in terminal:
        Server starting, log file 'output.txt' cleared.
        Server listening on port 12345 (UDP)

2. Start the client in Terminal 2
    - client must have same port as server

    run: ./client 127.0.0.1 12345


3. Clean project

    run: make clean

    This deletes executables and .o files

