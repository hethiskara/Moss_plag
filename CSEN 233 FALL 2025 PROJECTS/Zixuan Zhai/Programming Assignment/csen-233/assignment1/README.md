# COEN 233 Programming Assignment 1
## Custom UDP Protocol Implementation in C

This project implements a custom client-server protocol on top of UDP with error handling, acknowledgments, and automatic retransmission **in C programming language**.

---

## 📋 Protocol Specification

### Packet Identifiers
- **Start of Packet**: `0xFFFF`
- **End of Packet**: `0xFFFF`
- **Client ID**: Maximum `0xFF` (255)
- **Length**: Maximum `0xFF` (255)

### Packet Types
- **DATA**: `0xFFF1`
- **ACK (Acknowledge)**: `0xFFF2`
- **REJECT**: `0xFFF3`

### Reject Sub Codes
- **Out of Sequence**: `0xFFF4`
- **Length Mismatch**: `0xFFF5`
- **End of Packet Missing**: `0xFFF6`
- **Duplicate Packet**: `0xFFF7`

---

## 📦 Packet Formats

### DATA Packet
```
Bytes: 2 | 1 | 2 | 1 | 1 | 0-255 | 2
      [Start][ClientID][Type][SegNo][Len][Payload][End]
```

### ACK Packet
```
Bytes: 2 | 1 | 2 | 1 | 2
      [Start][ClientID][Type][SegNo][End]
```

### REJECT Packet
```
Bytes: 2 | 1 | 2 | 2 | 1 | 2
      [Start][ClientID][Type][SubCode][SegNo][End]
```

---

## 🚀 Getting Started

### Prerequisites
- **C Compiler**: GCC 4.8+ or Clang
- **Make**: GNU Make
- **OS**: Linux, macOS, or Unix-like system

### File Structure
```
csen-233/
├── protocol.h       # Protocol header file
├── protocol.c       # Protocol implementation
├── server.c         # UDP server implementation
├── client.c         # UDP client implementation
├── Makefile         # Build configuration
└── README_C.md      # This file
```

---

## 🔨 Building the Project

### Compile Everything
```bash
make
```

This will compile and create two executables:
- `server` - The UDP server program
- `client` - The UDP client program

### Clean Build Artifacts
```bash
make clean
```

### Clean All Generated Files
```bash
make cleanall
```

### View Makefile Help
```bash
make help
```

---

## 🏃 Running the Program

### Step 1: Start the Server
Open a terminal and run:
```bash
./server
```

The server will start on port `12345` by default.

**Custom port:**
```bash
./server 8080
```

### Step 2: Start the Client
Open a **separate** terminal and run:
```bash
./client
```

**Custom parameters:**
```bash
./client <client_id> <server_host> <server_port>
# Example: ./client 1 127.0.0.1 12345
```

---

## 📊 Program Behavior

### Phase 1: Correct Packets
The client sends 5 correct packets (segments 1-5):
- Each packet contains valid data
- Server validates and responds with ACK
- Client displays received ACKs

### Phase 2: Error Simulation
The client sends 5 packets demonstrating all error types:

1. **Packet 1 (Segment 6)**: ✅ Correct packet
   - Server responds with ACK

2. **Packet 2 (Segment 8)**: ❌ Out of Sequence
   - Client sends segment 8 when server expects segment 7
   - Server responds with REJECT (Out of Sequence)

3. **Packet 3 (Segment 7)**: ❌ Length Mismatch
   - Length field doesn't match actual payload size
   - Server responds with REJECT (Length Mismatch)

4. **Packet 4 (Segment 7)**: ❌ End of Packet Missing
   - End identifier is corrupted
   - Server responds with REJECT (End of Packet Missing)

5. **Packet 5 (Segment 6)**: ❌ Duplicate Packet
   - Resends already acknowledged segment 6
   - Server responds with REJECT (Duplicate Packet)

---

## ⏱️ Timeout and Retransmission

### Timer Mechanism
- **ACK Timer**: 3 seconds
- **Max Retries**: 3 attempts
- **Behavior**:
  1. Client sends packet and starts timer
  2. If no ACK/REJECT received within 3 seconds:
     - Display timeout error message
     - Retransmit the packet
     - Reset timer
  3. After 3 failed attempts:
     - Display "Server does not respond"
     - Move to next packet

---

## 🛠️ Error Handling

All four error types are demonstrated:

### 1. ACK Timeout Error
```
Timeout! ACK not received within 3 seconds
Retransmitting packet X (attempt Y)...
```

### 2. Out of Sequence Error
```
ERROR: Out of sequence packet!
  Expected segment: X
  Received segment: Y
-> Sent REJECT with sub-code: Out of Sequence
```

### 3. Length Mismatch Error
```
ERROR: Length mismatch detected!
  Length field: X
  Actual payload: Y
-> Sent REJECT with sub-code: Length Mismatch
```

### 4. End of Packet Missing Error
```
ERROR: End of packet identifier missing!
-> Sent REJECT with sub-code: End of Packet Missing
```

### 5. Duplicate Packet Error
```
ERROR: Duplicate packet detected!
  Segment X has already been received
-> Sent REJECT with sub-code: Duplicate Packet
```

---

## 📸 Capturing Output

### Save to Files
```bash
# Terminal 1: Server with output logging
./server 2>&1 | tee server_output.txt

# Terminal 2: Client with output logging
./client 2>&1 | tee client_output.txt
```

Then take screenshots or convert to PDF for submission.

---

## 🧪 Testing

### Quick Test
```bash
# Terminal 1
make && ./server

# Terminal 2  
make && ./client
```

### Verify Compilation
```bash
make clean && make
```

Should output:
```
Compiling server.c...
Compiling protocol.c...
Linking server...
Server compiled successfully!
Compiling client.c...
Linking client...
Client compiled successfully!
```

---

## 📝 Implementation Details

### Protocol Module (`protocol.h` / `protocol.c`)
- Defines all packet structures
- Handles serialization/deserialization using network byte order
- Validates packet integrity
- Creates DATA, ACK, and REJECT packets

### Server (`server.c`)
- Listens for incoming UDP packets
- Validates packet structure and sequence
- Sends ACK for valid packets
- Sends REJECT with appropriate sub-code for errors
- Tracks expected sequence per client
- Detects duplicate packets

### Client (`client.c`)
- Sends DATA packets to server
- Implements retry mechanism with timeout
- Handles ACK and REJECT responses
- Demonstrates all error scenarios
- Displays detailed status messages

---

## 🔍 Key Features

✅ **Complete Protocol Implementation**
- All packet types (DATA, ACK, REJECT)
- All error sub-codes
- Proper byte-level formatting with network byte order

✅ **Robust Error Handling**
- Out of sequence detection
- Length mismatch validation
- End marker verification
- Duplicate packet detection

✅ **Timeout and Retransmission**
- 3-second ACK timer using `setsockopt`
- Automatic retransmission (up to 3 times)
- "Server does not respond" message

✅ **Multi-Client Support**
- Server tracks each client independently
- Unique client IDs
- Per-client sequence tracking

✅ **Clean C Code**
- Well-structured and modular
- Comprehensive error checking
- Proper memory management
- Network byte order handling

---

## 🐛 Troubleshooting

### "Address already in use"
- Port is already bound by another process
- Wait a few seconds or use a different port
- Kill existing process: `lsof -ti:12345 | xargs kill -9` (macOS/Linux)
- Or use: `./server 8080` to use port 8080

### "Cannot connect to server" / "Connection refused"
- Server not running
- Wrong host/port specified
- Check firewall settings

### Compilation Errors
```bash
# Clean and rebuild
make clean && make

# Check GCC version (need 4.8+)
gcc --version
```

### Timeout on every packet
- Server not accessible
- Network/firewall blocking UDP
- Wrong server address

---

## 📤 Submission Checklist

- [ ] `protocol.h` - Protocol header
- [ ] `protocol.c` - Protocol implementation
- [ ] `server.c` - Server implementation
- [ ] `client.c` - Client implementation
- [ ] `Makefile` - Build configuration
- [ ] `README_C.md` - This documentation
- [ ] Screenshots/PDF showing:
  - [ ] Server output with all error types
  - [ ] Client output with ACKs and REJECTs
  - [ ] Timeout scenario (optional)
  - [ ] All 4 REJECT sub-codes displayed

---

## 💻 Code Statistics

```
Lines of Code:
  - protocol.h: ~150 lines
  - protocol.c: ~300 lines
  - server.c: ~300 lines
  - client.c: ~400 lines
  - Total: ~1,150 lines

Compilation:
  - Warnings: 0
  - Errors: 0
  - Standard: C99
```

---

## 🎯 Assignment Requirements Met

### ✅ Protocol Design
- [x] All packet identifiers correct
- [x] All packet types implemented
- [x] All reject sub-codes implemented
- [x] Correct byte-level format

### ✅ Basic Functionality
- [x] Client sends 5 correct packets
- [x] Server sends 5 ACKs
- [x] Client sends 5 more (1 correct, 4 errors)
- [x] Server responds appropriately

### ✅ Timer & Retransmission
- [x] 3-second timer using `setsockopt`
- [x] 3 retry attempts
- [x] "Server does not respond" message

### ✅ Error Handling (All 4 Types)
- [x] Out of sequence detected and rejected
- [x] Length mismatch detected and rejected
- [x] End missing detected and rejected
- [x] Duplicate packet detected and rejected

### ✅ Code Quality
- [x] Written in C programming language
- [x] Network byte order (big-endian)
- [x] Proper error checking
- [x] Clean code structure
- [x] Comprehensive comments

---

## 📚 C-Specific Implementation Notes

### Network Byte Order
- Uses `htons()` and `ntohs()` for 16-bit values
- Ensures portability across different architectures
- Big-endian network byte order

### Socket Programming
- Uses Berkeley sockets API
- `AF_INET` for IPv4
- `SOCK_DGRAM` for UDP
- `setsockopt` for timeout configuration

### Memory Management
- Stack-allocated buffers for efficiency
- No dynamic memory allocation needed
- Proper bounds checking

### Error Handling
- Checks all system call return values
- Uses `perror()` for error messages
- Graceful error recovery

---

## 👨‍💻 Author
COEN 233 Programming Assignment - C Implementation

## 📅 Date
November 2025

## 📖 References
- COEN 233 Programming Assignment Specification
- Stevens, W. Richard. "Unix Network Programming"
- RFC 768 - User Datagram Protocol

---

**Implementation complete and tested!** 🎉

