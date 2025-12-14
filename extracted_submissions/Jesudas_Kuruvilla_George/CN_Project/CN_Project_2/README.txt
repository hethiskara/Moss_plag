Assignment: COEN 233 - Custom UDP Protocol

Files:
1. server.c       - Server program
2. client_test.c  - Client program with multiple test scenarios
3. Verification_Database.txt - Subscriber database
4. Output.txt     - Sample output for reference

Instructions:

1. Open terminal in the project directory.
2. Compile the programs:

   gcc server.c -o server
   gcc client_test.c -o client_test

3. Start the server:

   ./server

4. Open another terminal to run the client test:

   ./client_test

5. Observe the outputs:
   - 0xFFFB : Subscriber exists and has paid (Access OK)
   - 0xFFF9 : Subscriber exists but not paid (Not Paid)
   - 0xFFFA : Subscriber does not exist or tech mismatch

Notes:
- Ensure Verification_Database.txt is in the same folder as server executable.
- The test client sends multiple requests to cover all scenarios automatically.
