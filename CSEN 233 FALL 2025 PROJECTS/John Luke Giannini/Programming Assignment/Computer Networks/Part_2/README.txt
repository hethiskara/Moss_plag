In Part 2, the subscriber number is treated as a string (e.g., 408-554-6805) matching the format in Verification_Database.txt. 
The packet Length field is set to the total bytes of Technology + SubscriberNo as specified.

From your Part_2 directory:
    make

From the server (terminal 1):
    ./server2 12346

From the client (terminal 2):
    ./client2 127.0.0.1 12346
