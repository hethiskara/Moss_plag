### **Compile and Run Instructions**

1. **Compile the Server and Client**
   Open a terminal in the project directory and run:

   ```bash
   gcc -o Server server_2.c packets_2.c
   gcc -o Client client_2.c packets_2.c
   ```

   This will create two executables: **Server** and **Client**.


2. **Run the Server**
   Start the server before running the client. In a terminal:

   ```bash
   ./Server
   ```

   The server will begin listening on port **12345** for incoming UDP requests.


3. **Run the Client**
   Open another terminal and start the client:

   ```bash
   ./Client
   ```

   You will be prompted to enter the test case number you want to execute.


4. **Testing Scenarios**
   Based on the subscriber information stored in the database, the server may return one of the following responses:

   * **Subscriber Not Found** – No matching record exists in the database.
   * **Technology Mismatch** – The subscriber exists, but the requested technology does not match their record.
   * **Not Paid** – The subscriber is registered for the technology but has unpaid dues.
   * **Access Granted** – The subscriber exists, the technology matches, and payment status is valid.


