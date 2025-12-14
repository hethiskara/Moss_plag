# UDP Client-Server Application

This project implements a simple UDP client–server communication system.
The server validates incoming packets and responds with **ACK** or **REJECT** messages depending on the scenario.

---

## 1. Compilation Instructions

Open a terminal in the project directory and compile the files using:

```bash
gcc -c packet.c -o packet.o
gcc UDPclient_1.c packet.o -o Client
gcc UDPserver_1.c packet.o -o Server

After compilation, the following executables will be created:

    1.Server
    2.Client

## 2. Running the Server
The server must be started before running the client.

```bash
./Server

The server will begin listening for UDP requests on port 12345.

## 3. Running the Client
Open another terminal and start the client:

```bash
./Client

Once started, choose the test case you want to execute from the menu.

## 4. Test Scenarios

The system supports testing various conditions, including:

    0. Normal Packet Flow Scenario(with no errors)
    1. Out-of-Sequence Packets Scenario
    2. Incorrect Packet Length Scenario
    3. Invalid End ID Scenario
    4. Duplicate Packets Scenario
