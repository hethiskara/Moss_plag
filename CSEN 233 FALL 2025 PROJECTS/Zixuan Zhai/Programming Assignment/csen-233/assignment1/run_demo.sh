#!/bin/bash

# COEN 233 Programming Assignment 1
# Demo script for C implementation

echo "=========================================="
echo "COEN 233 - Assignment 1 Demo (C Version)"
echo "=========================================="
echo ""
echo "This script will:"
echo "1. Compile the programs"
echo "2. Start the server in the background"
echo "3. Wait 2 seconds"
echo "4. Run the client"
echo "5. Stop the server when done"
echo ""
echo "Press Ctrl+C to exit at any time"
echo ""

# Go to project root and compile
echo "Compiling Assignment 1..."
cd .. && make clean > /dev/null 2>&1
make assignment1

if [ $? -ne 0 ]; then
    echo "ERROR: Compilation failed!"
    exit 1
fi

cd assignment1

echo ""
echo "Compilation successful!"
echo ""

# Start server in background
echo "Starting server..."
./server > server_output.txt 2>&1 &
SERVER_PID=$!
echo "Server started (PID: $SERVER_PID)"
echo "Server output is being saved to: server_output.txt"
echo ""

# Wait for server to initialize
sleep 2

# Run client
echo "Starting client..."
echo "=========================================="
./client

# Give server time to flush output
sleep 1

# Cleanup
echo ""
echo "=========================================="
echo "Demo completed!"
echo ""
echo "Stopping server..."
kill -9 $SERVER_PID 2>/dev/null || true
sleep 0.5

echo ""
echo "Output files generated:"
echo "  - server_output.txt (server console output)"
echo ""
echo "To view server output:"
echo "  cat server_output.txt"
echo ""
echo "To run manually:"
echo "  Terminal 1: cd assignment1 && ./server"
echo "  Terminal 2: cd assignment1 && ./client"
echo ""
