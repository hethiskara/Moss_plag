#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include "protocol.h"
#include "utils.h"

#define MAX_SUBSCRIBERS 100
#define DATABASE_FILE "Verification_Database.txt"

typedef struct {
    char subscriber_no[20];
    uint8_t technology;
    int paid;  // 1 = paid, 0 = not paid
} subscriber_record;

subscriber_record database[MAX_SUBSCRIBERS];
int db_count = 0;

// Load database from file
int load_database(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("Error: Cannot open database file %s\n", filename);
        return -1;
    }
    
    char line[256];
    db_count = 0;
    
    while (fgets(line, sizeof(line), file) && db_count < MAX_SUBSCRIBERS) {
        // Parse line: "408-554-6805 04 1"
        char sub_no[20];
        int tech, paid;
        
        if (sscanf(line, "%s %d %d", sub_no, &tech, &paid) == 3) {
            strncpy(database[db_count].subscriber_no, sub_no, sizeof(database[db_count].subscriber_no) - 1);
            database[db_count].technology = (uint8_t)tech;
            database[db_count].paid = paid;
            db_count++;
        }
    }
    
    fclose(file);
    printf("Loaded %d subscriber records from database\n", db_count);
    return db_count;
}

// Find subscriber in database
int find_subscriber(const char *subscriber_no, uint8_t technology, int *paid) {
    for (int i = 0; i < db_count; i++) {
        if (strcmp(database[i].subscriber_no, subscriber_no) == 0) {
            if (database[i].technology == technology) {
                *paid = database[i].paid;
                return 1;  // Found with matching technology
            }
        }
    }
    return 0;  // Not found or technology mismatch
}

// Convert subscriber bytes to string for comparison
void bytes_to_subscriber_str(const uint8_t *bytes, char *str) {
    subscriber_bytes_to_str(bytes, str, 20);
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    access_request_packet recv_pkt;
    access_response_packet resp_pkt;
    
    // Load database
    if (load_database(DATABASE_FILE) < 0) {
        return 1;
    }
    
    // Create socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        return 1;
    }
    
    // Bind
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        return 1;
    }
    
    printf("Server running on port 8080...\n");
    printf("Waiting for access permission requests...\n\n");
    
    while (1) {
        // Receive request
        recvfrom(sockfd, &recv_pkt, sizeof(recv_pkt), 0,
                 (struct sockaddr*)&client_addr, &addr_len);
        
        // Convert from network byte order
        recv_pkt.start_id = ntohs(recv_pkt.start_id);
        recv_pkt.acc_per = ntohs(recv_pkt.acc_per);
        recv_pkt.end_id = ntohs(recv_pkt.end_id);
        
        // Convert subscriber number to string
        char subscriber_str[20];
        bytes_to_subscriber_str(recv_pkt.subscriber_no, subscriber_str);
        
        printf("Received access request:\n");
        printf("  Client ID: %d\n", recv_pkt.client_id);
        printf("  Segment No: %d\n", recv_pkt.segment_no);
        printf("  Subscriber: %s\n", subscriber_str);
        printf("  Technology: %dG\n", recv_pkt.technology);
        printf("  Payload: %s\n", recv_pkt.payload);
        
        // Verify subscriber
        int paid = 0;
        int found = find_subscriber(subscriber_str, recv_pkt.technology, &paid);
        
        // Build response
        resp_pkt.start_id = htons(START_OF_PKT);
        resp_pkt.client_id = recv_pkt.client_id;
        resp_pkt.segment_no = recv_pkt.segment_no;
        resp_pkt.technology = recv_pkt.technology;
        memcpy(resp_pkt.subscriber_no, recv_pkt.subscriber_no, 5);
        resp_pkt.end_id = htons(END_OF_PKT);
        
        if (!found) {
            // Subscriber does not exist (not found OR technology mismatch)
            resp_pkt.type = htons(NOT_EXIST);
            resp_pkt.length = snprintf(resp_pkt.payload, sizeof(resp_pkt.payload),
                                      "Subscriber %s with technology %dG does not exist in database",
                                      subscriber_str, recv_pkt.technology);
            printf("  Response: NOT_EXIST (0XFFFA)\n");
        } else if (!paid) {
            // Subscriber has not paid
            resp_pkt.type = htons(NOT_PAID);
            resp_pkt.length = snprintf(resp_pkt.payload, sizeof(resp_pkt.payload),
                                      "Subscriber %s has not paid for %dG service",
                                      subscriber_str, recv_pkt.technology);
            printf("  Response: NOT_PAID (0XFFF9)\n");
        } else {
            // Access permitted
            resp_pkt.type = htons(ACC_OK);
            resp_pkt.length = snprintf(resp_pkt.payload, sizeof(resp_pkt.payload),
                                      "Subscriber %s is permitted to access %dG network",
                                      subscriber_str, recv_pkt.technology);
            printf("  Response: ACC_OK (0XFFFB)\n");
        }
        
        printf("\n");
        
        // Send response
        sendto(sockfd, &resp_pkt, sizeof(resp_pkt), 0,
               (struct sockaddr*)&client_addr, addr_len);
    }
    
    return 0;
}

