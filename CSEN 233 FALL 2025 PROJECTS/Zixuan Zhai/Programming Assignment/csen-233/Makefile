# Makefile for COEN 233 Programming Assignments
# 作业1: Custom UDP Protocol (自定义UDP协议)
# 作业2: Access Permission Verification (访问权限验证)

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LDFLAGS = 

# ===== Assignment 1 Paths =====
A1_SRC_DIR = assignment1/src
A1_BUILD_DIR = assignment1
A1_PROTOCOL_SRC = $(A1_SRC_DIR)/protocol.c
A1_SERVER_SRC = $(A1_SRC_DIR)/server.c
A1_CLIENT_SRC = $(A1_SRC_DIR)/client.c
A1_PROTOCOL_OBJ = $(A1_BUILD_DIR)/protocol.o
A1_SERVER_OBJ = $(A1_BUILD_DIR)/server.o
A1_CLIENT_OBJ = $(A1_BUILD_DIR)/client.o
A1_SERVER_EXEC = $(A1_BUILD_DIR)/server
A1_CLIENT_EXEC = $(A1_BUILD_DIR)/client

# ===== Assignment 2 Paths =====
A2_SRC_DIR = assignment2/src
A2_BUILD_DIR = assignment2
A2_PROTOCOL_SRC = $(A2_SRC_DIR)/protocol2.c
A2_SERVER_SRC = $(A2_SRC_DIR)/server2.c
A2_CLIENT_SRC = $(A2_SRC_DIR)/client2.c
A2_PROTOCOL_OBJ = $(A2_BUILD_DIR)/protocol2.o
A2_SERVER_OBJ = $(A2_BUILD_DIR)/server2.o
A2_CLIENT_OBJ = $(A2_BUILD_DIR)/client2.o
A2_SERVER_EXEC = $(A2_BUILD_DIR)/server2
A2_CLIENT_EXEC = $(A2_BUILD_DIR)/client2

# ===== Default Target =====
all: assignment1 assignment2

# ===== Assignment 1 Targets =====
assignment1: $(A1_SERVER_EXEC) $(A1_CLIENT_EXEC)
	@echo "✓ Assignment 1 compiled successfully!"

$(A1_SERVER_EXEC): $(A1_SERVER_OBJ) $(A1_PROTOCOL_OBJ)
	@echo "Linking Assignment 1 server..."
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(A1_CLIENT_EXEC): $(A1_CLIENT_OBJ) $(A1_PROTOCOL_OBJ)
	@echo "Linking Assignment 1 client..."
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(A1_PROTOCOL_OBJ): $(A1_PROTOCOL_SRC) $(A1_SRC_DIR)/protocol.h
	@echo "Compiling protocol.c..."
	$(CC) $(CFLAGS) -c $< -o $@

$(A1_SERVER_OBJ): $(A1_SERVER_SRC) $(A1_SRC_DIR)/protocol.h
	@echo "Compiling server.c..."
	$(CC) $(CFLAGS) -c $< -o $@

$(A1_CLIENT_OBJ): $(A1_CLIENT_SRC) $(A1_SRC_DIR)/protocol.h
	@echo "Compiling client.c..."
	$(CC) $(CFLAGS) -c $< -o $@

# ===== Assignment 2 Targets =====
assignment2: $(A2_SERVER_EXEC) $(A2_CLIENT_EXEC)
	@echo "✓ Assignment 2 compiled successfully!"

$(A2_SERVER_EXEC): $(A2_SERVER_OBJ) $(A2_PROTOCOL_OBJ)
	@echo "Linking Assignment 2 server..."
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(A2_CLIENT_EXEC): $(A2_CLIENT_OBJ) $(A2_PROTOCOL_OBJ)
	@echo "Linking Assignment 2 client..."
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(A2_PROTOCOL_OBJ): $(A2_PROTOCOL_SRC) $(A2_SRC_DIR)/protocol2.h
	@echo "Compiling protocol2.c..."
	$(CC) $(CFLAGS) -c $< -o $@

$(A2_SERVER_OBJ): $(A2_SERVER_SRC) $(A2_SRC_DIR)/protocol2.h
	@echo "Compiling server2.c..."
	$(CC) $(CFLAGS) -c $< -o $@

$(A2_CLIENT_OBJ): $(A2_CLIENT_SRC) $(A2_SRC_DIR)/protocol2.h
	@echo "Compiling client2.c..."
	$(CC) $(CFLAGS) -c $< -o $@

# ===== Clean Targets =====
clean:
	@echo "Cleaning build artifacts..."
	rm -f $(A1_BUILD_DIR)/*.o $(A1_SERVER_EXEC) $(A1_CLIENT_EXEC)
	rm -f $(A2_BUILD_DIR)/*.o $(A2_SERVER_EXEC) $(A2_CLIENT_EXEC)
	rm -f *~ *.o
	@echo "✓ Cleanup complete!"

cleanall: clean
	@echo "Removing output files..."
	rm -f $(A1_BUILD_DIR)/*_output.txt
	rm -f $(A2_BUILD_DIR)/*_output.txt
	@echo "✓ All generated files removed!"

# ===== Run Targets =====
run-server1:
	@echo "Starting Assignment 1 server..."
	@cd assignment1 && ./server

run-client1:
	@echo "Starting Assignment 1 client..."
	@cd assignment1 && ./client

run-server2:
	@echo "Starting Assignment 2 server..."
	@cd assignment2 && ./server2

run-client2:
	@echo "Starting Assignment 2 client..."
	@cd assignment2 && ./client2

demo1:
	@echo "Running Assignment 1 demo..."
	@cd assignment1 && bash run_demo.sh

demo2:
	@echo "Running Assignment 2 demo..."
	@cd assignment2 && bash run_assignment2.sh

# ===== Help =====
help:
	@echo "════════════════════════════════════════════════════"
	@echo "  COEN 233 Programming Assignments - Makefile"
	@echo "════════════════════════════════════════════════════"
	@echo ""
	@echo "Build Targets:"
	@echo "  all           Build both assignments (default)"
	@echo "  assignment1   Build Assignment 1 only"
	@echo "  assignment2   Build Assignment 2 only"
	@echo "  clean         Remove build artifacts"
	@echo "  cleanall      Remove all generated files"
	@echo ""
	@echo "Run Targets:"
	@echo "  run-server1   Run Assignment 1 server"
	@echo "  run-client1   Run Assignment 1 client"
	@echo "  run-server2   Run Assignment 2 server"
	@echo "  run-client2   Run Assignment 2 client"
	@echo "  demo1         Run Assignment 1 demo script"
	@echo "  demo2         Run Assignment 2 demo script"
	@echo ""
	@echo "Examples:"
	@echo "  make              # Build everything"
	@echo "  make assignment1  # Build Assignment 1"
	@echo "  make demo1        # Run Assignment 1 demo"
	@echo "  make demo2        # Run Assignment 2 demo"
	@echo "  make clean        # Clean build files"
	@echo ""

.PHONY: all assignment1 assignment2 clean cleanall \
        run-server1 run-client1 run-server2 run-client2 \
        demo1 demo2 help
