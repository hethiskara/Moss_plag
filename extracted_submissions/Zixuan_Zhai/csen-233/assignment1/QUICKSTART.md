# Quick Start Guide - C Implementation

## 🚀 Get Started in 3 Steps

### Step 1: Compile the Code

```bash
cd /Users/wangzhendong/Workspace/coding/scu/csen-233
make
```

You should see:
```
Compiling server.c...
Compiling protocol.c...
Linking server...
Server compiled successfully!
Compiling client.c...
Linking client...
Client compiled successfully!
```

### Step 2: Run the Server

**Terminal 1** - Start the server:
```bash
./server
```

You should see:
```
Server started on 0.0.0.0:12345
Waiting for packets from client...
```

### Step 3: Run the Client

**Terminal 2** - Run the client:
```bash
./client
```

The client will automatically:
1. Send 5 correct packets → Server responds with ACKs
2. Send 5 error packets → Server responds with appropriate REJECTs
3. Complete and exit

---

## ✅ Verify All Errors Shown

Check that you see these error messages:

✅ **Out of Sequence** - Server expects packet 7, receives packet 8  
✅ **Length Mismatch** - Length field doesn't match payload size  
✅ **End Missing** - End of packet identifier corrupted  
✅ **Duplicate** - Packet already received  

---

## 🔨 Common Commands

### Rebuild Everything
```bash
make clean && make
```

### Run Server on Custom Port
```bash
./server 8080
```

### Run Client with Custom Parameters
```bash
./client 1 127.0.0.1 12345
```

### Save Output to Files
```bash
# Terminal 1
./server 2>&1 | tee server_output.txt

# Terminal 2
./client 2>&1 | tee client_output.txt
```

---

## 🆘 Troubleshooting

**"make: command not found"**
- Install build tools: `xcode-select --install` (macOS)
- Or install `build-essential` (Linux)

**"Address already in use"**
```bash
# Find and kill the process
lsof -ti:12345 | xargs kill -9

# Or use a different port
./server 8080
```

**Compilation errors**
```bash
# Check GCC version
gcc --version

# Should be 4.8 or higher
```

---

## 📸 For Submission

1. **Run both programs**
2. **Take screenshots** showing:
   - Server terminal with all error messages
   - Client terminal with packets sent and responses
3. **Or save to files** and convert to PDF

---

## 📁 Important Files for Submission

```
Required Files:
├── protocol.h          ← Protocol header
├── protocol.c          ← Protocol implementation  
├── server.c            ← Server program
├── client.c            ← Client program
├── Makefile            ← Build configuration
├── README_C.md         ← Documentation
└── screenshots.pdf     ← All 4 error types shown
```

---

**That's it! Your C implementation is ready!** 🎉

For detailed documentation, see `README_C.md`.

