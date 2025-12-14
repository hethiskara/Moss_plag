#!/bin/bash

# COEN 233 Programming Assignment 2
# Demo script for Access Permission Verification

echo "════════════════════════════════════════════════════"
echo "COEN 233 - Assignment 2 Demo"
echo "Access Permission Verification System"
echo "════════════════════════════════════════════════════"
echo ""
echo "This script will:"
echo "1. Compile the programs"
echo "2. Start the server (loads database)"
echo "3. Wait 2 seconds"
echo "4. Run the client (tests multiple scenarios)"
echo "5. Stop the server"
echo ""
echo "Press Ctrl+C to exit at any time"
echo ""

# Go to project root and compile
echo "Compiling Assignment 2..."
cd .. && make clean > /dev/null 2>&1
make assignment2

if [ $? -ne 0 ]; then
    echo "ERROR: Compilation failed!"
    exit 1
fi

cd assignment2

echo ""
echo "Compilation successful!"
echo ""

# Start server2 in background
echo "Starting server2..."
./server2 > server2_output.txt 2>&1 &
SERVER_PID=$!
echo "Server2 started (PID: $SERVER_PID)"
echo "Server output is being saved to: server2_output.txt"
echo ""

# Wait for server to initialize and load database
sleep 3

# Run client2
echo "Starting client2..."
echo "════════════════════════════════════════════════════"
./client2

# Give server time to flush output
sleep 1

# Cleanup
echo ""
echo "════════════════════════════════════════════════════"
echo "Demo completed!"
echo ""
echo "Stopping server2..."
kill -9 $SERVER_PID 2>/dev/null || true
sleep 0.5

echo ""
echo "Output files generated:"
echo "  - server2_output.txt (server console output)"
echo ""
echo "To view server output:"
echo "  cat server2_output.txt"
echo ""
echo "To run manually:"
echo "  Terminal 1: cd assignment2 && ./server2"
echo "  Terminal 2: cd assignment2 && ./client2"
echo ""
