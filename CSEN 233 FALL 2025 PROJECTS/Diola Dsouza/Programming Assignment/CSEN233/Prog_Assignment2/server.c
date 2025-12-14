/*
Name: Diola Chryselle Dsouza
SCU ID: 07700024957
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "protocol.h"
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define SERVER_PORT 8080
#define DB_FILE "Verification_Database.txt"

// Verification Database structure
typedef struct {
    uint64_t subscriber_no;
    uint8_t technology;
    int paid;
} DBRecord;

DBRecord dbRecords[100];
int DB_size = 0;

// Function to create a UDP socket and return it to main
int create_udp_socket() {
    int server_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (server_socket < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT);
    
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }
    
    return server_socket;
}

// Function to load verification database
void load_database_info() {
    FILE *filePtr = fopen(DB_FILE, "r");
    if (!filePtr) {
        printf("Error: Unable to open database file\n");
        exit(1);
    }
    else {
        char line[100];
        DB_size = 0;
        
        while (fgets(line, sizeof(line), filePtr) && DB_size < 100) {
            unsigned long sub_no;
            int tech, paid;
            
            if (sscanf(line, "%lu %d %d", &sub_no, &tech, &paid) == 3) {
                dbRecords[DB_size].subscriber_no = sub_no;
                dbRecords[DB_size].technology = (uint8_t)tech;
                dbRecords[DB_size].paid = paid;
                DB_size++;
                
                printf("Loaded Subscriber Record into Database:\n Subsriber No:  %lu, Tech: %d, Paid: %d\n", sub_no, tech, paid);
            }
        }
        fclose(filePtr);
        printf("Database loaded successfully. Total records: %d\n\n", DB_size);
    }
}

// Function to find subscriber in the verification database
int search_subscriber_record(uint64_t subscriber_no, uint8_t technology, int *paid) {
    for (int i = 0; i < DB_size; i++) {
        if (dbRecords[i].subscriber_no == subscriber_no) {
            if (dbRecords[i].technology == technology) {
                *paid = dbRecords[i].paid;
                return 1; // Subscriber found with matching technology
            } else {
                return 0; // Subscriber found but technology doesn't match
            }
        }
    }
    return -1; // Subscriber not found
}

// Function to create access response packet
AccessResponsePacket create_response_packet(uint8_t client_id, uint16_t packet_type, uint8_t segment_no, uint8_t technology, uint64_t src_subscriber_no) {
    AccessResponsePacket response_packet;
    response_packet.start_packet_id = htons(START_ID);
    response_packet.client_id = client_id;
    response_packet.packet_type = htons(packet_type);
    response_packet.segment_no = segment_no;
    response_packet.length = 7; // 1 byte tech + 5 bytes subscriber + 1 byte (reserved)
    response_packet.technology = technology;
    response_packet.src_subscriber_no = src_subscriber_no;
    response_packet.end_packet_id = htons(END_ID);
    return response_packet;
}

// Function to process access requests
void process_access_request(int server_socket, AccessRequestPacket *request_packet, struct sockaddr_in *client_addr) {
    // Print information of received access request from client
    printf("\nReceived Access Request:\n");
    printf("  Start of Packet ID: %d\n", ntohs(request_packet->start_packet_id));
    printf("  Client ID: %d\n", request_packet->client_id);
    printf("  Packet Type: 0x%04X\n", ntohs(request_packet->packet_type));
    printf("  Segment No: %d\n", request_packet->segment_no);
    printf("  Length: %d\n", request_packet->length);
    printf("  Technology: %d\n", request_packet->technology);
    printf("  Source Subscriber No: %lu\n", request_packet->src_subscriber_no);
    printf("  End of Packet ID: %d\n", ntohs(request_packet->end_packet_id));
    
    int paid;
    int result = search_subscriber_record(request_packet->src_subscriber_no, request_packet->technology, &paid);
    
    AccessResponsePacket response_packet;
    const char *status_msg = "";
    
    // Check if the subscriber exists in the database and based on the return value, assign appropriate packet types
    if (result == 1) {
        // Subscriber found with matching technology
        if (paid == 1) {
            status_msg = "ACCESS OK - Subscriber access permitted";
            response_packet = create_response_packet(request_packet->client_id, ACCESS_OK, request_packet->segment_no, 
                              request_packet->technology, request_packet->src_subscriber_no);
        } else {
            status_msg = "NOT PAID - Subscriber has not paid";
            response_packet = create_response_packet(request_packet->client_id, NOT_PAID, request_packet->segment_no, 
                              request_packet->technology, request_packet->src_subscriber_no);
        }
    } else if (result == 0) {
        // Subscriber found but technology doesn't match
        status_msg = "NOT EXIST - Subscriber found but technology does not match";
        response_packet = create_response_packet(request_packet->client_id, NOT_EXIST, request_packet->segment_no, request_packet->technology, 
                   request_packet->src_subscriber_no);
    } else {
        // Subscriber not found
        status_msg = "NOT EXIST - Subscriber does not exist in database";
        response_packet = create_response_packet(request_packet->client_id, NOT_EXIST, request_packet->segment_no, request_packet->technology, 
                   request_packet->src_subscriber_no);
    }
    
    // Send response to client after verifying the validity of the request
    sendto(server_socket, &response_packet, sizeof(response_packet), 0, (struct sockaddr*)client_addr, sizeof(*client_addr));
    
    printf("  Server responded with status: %s\n", status_msg);
    printf("  Response sent with type: 0x%04X\n\n", ntohs(response_packet.packet_type));
}

// Function to process requests
void process_requests(int server_socket) {
    struct sockaddr_in client_addr;
    socklen_t len = sizeof(client_addr);
    
    printf("Access Control Server listening on port %d\n", SERVER_PORT);
    printf("Database file: %s\n", DB_FILE);
    
    while (1) {
        char buffer[sizeof(AccessRequestPacket)];
        memset(&client_addr, 0, sizeof(client_addr));
        
        int n = recvfrom(server_socket, buffer, sizeof(buffer), 0, (struct sockaddr*)&client_addr, &len);
        
        if (n > 0) {
            AccessRequestPacket *request_packet = (AccessRequestPacket*)buffer;
            // Conditional statement to check if it is an access permission request
            if (ntohs(request_packet->packet_type) == ACCESS_PERMISSION && 
                ntohs(request_packet->start_packet_id) == START_ID) {
                process_access_request(server_socket, request_packet, &client_addr);
            }
        }
    }
}

int main() {
    // Function call to load the verification database (txt file)
    load_database_info();
    
    // Function call to create UDP socket
    int server_socket = create_udp_socket();
    
    printf("***** Access Control Server Started *****\n");
    printf("***** Server Listening on port %d *****\n", SERVER_PORT);
    
    // Process access requests from clients
    process_requests(server_socket);
    
    close(server_socket);
    return 0;
}