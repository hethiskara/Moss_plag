# CSEN 233 – Program Assignments 1 & 2

## 📌 Program Assignment 1

### **1. Prerequisites**

* C compiler (e.g., `clang` or `gcc`)
* Unix-like environment (macOS / Linux)

### **2. Files Included**

* `server.c`
* `client.c`
* `protocol.h`
* `README.md`
* (Screenshots included as separate attachments)

---

### **3. How to Compile**

Open **two terminal windows** in the project directory.

#### **Terminal 1 — Compile Server**

```bash
clang server.c -o server
```

#### **Terminal 2 — Compile Client**

```bash
clang client.c -o client
```

---

### **4. How to Run**

You **must start the server first**.

#### **Terminal 1 — Run Server**

```bash
./server
```

You should see:

```
Server listening on port 8080...
```

#### **Terminal 2 — Run Client**

```bash
./client
```

The client will run its **2-phase simulation**, print all output, then exit.

---

---

## 📌 Program Assignment 2

### **1. Prerequisites**

* C compiler (e.g., `clang` or `gcc`)
* Unix-like environment (macOS / Linux)

### **2. Files Included**

* `server2.c`
* `client2.c`
* `protocol2.h`
* `Verification_Database.txt`
* `README.md`

---

### **3. How to Compile**

Open **two terminal windows** in the project directory.

#### **Terminal 1 — Compile Server**

```bash
clang server2.c -o server2
```

#### **Terminal 2 — Compile Client**

```bash
clang client2.c -o client2
```

---

### **4. How to Run**

You **must start the server first**.

#### **Terminal 1 — Run Server**

```bash
./server2
```

The server will:

* Load the verification database
* Print the database entries
* Print:

  ```
  Server listening on port 8080...
  ```

#### **Terminal 2 — Run Client**

```bash
./client2
```

The client will run **4 simulation cases**, print all
`Received Response...` messages, then exit.
