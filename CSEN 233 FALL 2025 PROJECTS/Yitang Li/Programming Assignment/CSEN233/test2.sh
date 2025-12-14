#!/usr/bin/env bash
# Automated test script for Assignment 2
# Compile server2 and client2 if missing
if [ ! -f server2 ] || [ ! -f client2 ]; then
  echo "Compiling server2 and client2..."
  make assignment2
fi

set -e

# Database file, create default if missing
DB_FILE="Verification_Database.txt"
if [ ! -f "$DB_FILE" ]; then
  echo "Database file not found, creating sample database..."
cat <<EOF > "$DB_FILE"
408-554-6805 04 1
408-666-8821 03 0
408-680-8821 02 1
EOF
fi

PORT=8080

# Start server2
./server2 $PORT &
SERVER_PID=$!
sleep 1

echo "Starting Assignment2 tests..."

test_case() {
  desc="$1"
  cmd="$2"
  echo "==== $desc ===="
  output=$($cmd)
  echo "Command: $cmd"
  echo "Output: $output"
  echo
}

# Test A: Paid & Tech Match
test_case "Test A: Paid & Tech Match" "./client2 127.0.0.1 $PORT 1 4 408-554-6805"
# Test B: Not Paid
test_case "Test B: Not Paid" "./client2 127.0.0.1 $PORT 1 3 408-666-8821"
# Test C: Subscriber Not Exist
test_case "Test C: Subscriber Not Exist" "./client2 127.0.0.1 $PORT 1 2 123-456-7890"
# Test D: Tech Mismatch
test_case "Test D: Tech Mismatch" "./client2 127.0.0.1 $PORT 1 2 408-554-6805"

# End tests
kill $SERVER_PID
echo "All tests completed"
