#!/usr/bin/env bash
# Automated test script for Assignment 1
# Compile server1 and client1 if missing
if [ ! -f server1 ] || [ ! -f client1 ]; then
  echo "Compiling server1 and client1..."
  make assignment1
fi

set -e

PORT=8081

# Start server1
./server1 $PORT &
SERVER_PID=$!
sleep 1

echo "Starting Assignment1 tests..."

echo "---- Running client1 ----"
./client1 127.0.0.1 $PORT 1

echo "---- Tests completed ----"
# Stop server
kill $SERVER_PID
