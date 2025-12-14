# COEN 233 Programming Assignments
## UDP Network Protocol Implementation in C



## 📚 Project Structure

```
csen-233/
├── assignment1/              # Programming Assignment 1
│   ├── src/                 # Source code
│   │   ├── protocol.h       # Protocol definitions
│   │   ├── protocol.c       # Protocol implementation
│   │   ├── server.c         # Server program
│   │   └── client.c         # Client program
│   ├── docs/                # Documentation (中文文档)
│   │   ├── 作业说明_中文.md    # Assignment explanation
│   │   └── 代码注释说明.md     # Code comments guide
│   ├── README.md            # Assignment 1 guide
│   ├── QUICKSTART.md        # Quick start guide
│   └── run_demo.sh          # Demo script
│
├── assignment2/              # Programming Assignment 2
│   ├── src/                 # Source code
│   │   ├── protocol2.h      # Protocol definitions
│   │   ├── protocol2.c      # Protocol implementation
│   │   ├── server2.c        # Server program
│   │   └── client2.c        # Client program
│   ├── docs/                # Documentation (中文文档)
│   │   └── 作业2说明_中文.md   # Assignment explanation
│   ├── Verification_Database.txt  # Subscriber database
│   ├── README.md            # Assignment 2 guide
│   └── run_assignment2.sh   # Demo script
│
├── Makefile                 # Main build file
└── README.md                # This file
```

---

## 🎯 Assignment Overview

### Assignment 1: Custom UDP Protocol with Error Detection
**Focus**: Data transmission reliability

**Features**:
- Custom packet format (DATA, ACK, REJECT)
- 4 types of error detection:
  - Out of sequence
  - Length mismatch
  - End of packet missing
  - Duplicate packets
- Timeout and retransmission (3 sec, 3 retries)

**Quick Start**:
```bash
make assignment1
cd assignment1 && bash run_demo.sh
```

### Assignment 2: Access Permission Verification System
**Focus**: Network access authentication

**Features**:
- Database-driven subscriber verification
- Technology type matching (2G/3G/4G/5G)
- Payment status checking
- 4 types of responses:
  - Access OK
  - Not Paid
  - Not Exist (number not found)
  - Not Exist (technology mismatch)

**Quick Start**:
```bash
make assignment2
cd assignment2 && bash run_assignment2.sh
```

---

## 🚀 Getting Started

### Prerequisites
- **C Compiler**: GCC 4.8+ or Clang
- **Make**: GNU Make
- **OS**: Linux, macOS, or Unix-like system

### Build Instructions

**Build Everything:**
```bash
make all
```

**Build Individual Assignments:**
```bash
make assignment1    # Build Assignment 1
make assignment2    # Build Assignment 2
```

**Clean:**
```bash
make clean          # Remove build artifacts
make cleanall       # Remove all generated files
```



---

## 📖 Documentation

### English Documentation
- `assignment1/README.md` - Assignment 1 complete guide
- `assignment1/QUICKSTART.md` - Quick start guide
- `assignment2/README.md` - Assignment 2 complete guide


---

## 📊 Testing

### Assignment 1 Tests
- ✅ 5 correct packets → 5 ACKs
- ✅ Out of sequence error
- ✅ Length mismatch error
- ✅ End missing error
- ✅ Duplicate packet error

### Assignment 2 Tests
- ✅ Valid subscriber (paid) → Access OK
- ✅ Valid subscriber (not paid) → Not Paid
- ✅ Number not in database → Not Exist
- ✅ Technology mismatch → Not Exist
- ✅ Multiple technology types (2G/3G/4G/5G)


## 📝 For Submission

### Assignment 1
**Required files**:
- Source: `assignment1/src/*.c`, `assignment1/src/*.h`
- Build: `Makefile`
- Docs: `assignment1/README.md`
- Screenshots showing all 4 error types

### Assignment 2
**Required files**:
- Source: `assignment2/src/*.c`, `assignment2/src/*.h`
- Database: `assignment2/Verification_Database.txt`
- Build: `Makefile`
- Docs: `assignment2/README.md`
- Screenshots showing all 4 response types

---
