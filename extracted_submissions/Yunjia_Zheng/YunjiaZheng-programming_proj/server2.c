#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "protocol2.h"

#define DATABASE_FILE "Verification_Database.txt"
#define MAX_DB_ENTRIES 10

// Database entry structure
struct DB_Entry {
    uint32_t subscriber_no;
    uint8_t  technology;
    uint8_t  paid;
};

struct DB_Entry database[MAX_DB_ENTRIES];
int db_entry_count = 0;

// Verification status
typedef enum {
    VERIFY_OK,
    VERIFY_NOT_PAID,
    VERIFY_NOT_EXIST
} VerifyStatus;

// Convert phone string to uint32_t
uint32_t phone_str_to_int(char *phone_str) {
    char num_only[11];
    int j = 0;
    for (int i = 0; phone_str[i] != '\0'; i++) {
        if (phone_str[i] >= '0' && phone_str[i] <= '9') {
            num_only[j++] = phone_str[i];
        }
    }
    num_only[j] = '\0';
    return (uint32_t)atoll(num_only);
}

// Load database from file
void loadDatabase() {
    FILE *fp = fopen(DATABASE_FILE, "r");
    if (fp == NULL) {
        perror("Error: Cannot open Verification_Database.txt");
        exit(EXIT_FAILURE);
    }

    char phone_str[20];
    int tech, paid_status;
    
    while (fscanf(fp, "%s %d %d", phone_str, &tech, &paid_status) != EOF) {
        if (db_entry_count < MAX_DB_ENTRIES) {
            database[db_entry_count].subscriber_no = phone_str_to_int(phone_str);
            database[db_entry_count].technology = (uint8_t)tech;
            database[db_entry_count].paid = (uint8_t)paid_status;
            printf("Loaded DB entry: %s (%u), Tech: %d, Paid: %d\n",
                   phone_str, database[db_entry_count].subscriber_no,
                   database[db_entry_count].technology, database[db_entry_count].paid);
            db_entry_count++;
        }
    }
    fclose(fp);
    printf("Database loaded. %d entries.\n", db_entry_count);
}

// Verify subscriber against database
VerifyStatus verifySubscriber(uint32_t sub_no, uint8_t tech) {
    for (int i = 0; i < db_entry_count; i++) {
        if (database[i].subscriber_no == sub_no) {
            if (database[i].technology != tech) {
                printf("  -> Subscriber %u found, but Tech mismatch (Req: %d, DB: %d)\n", sub_no, tech, database[i].technology);
                return VERIFY_NOT_EXIST;
            }
            if (database[i].paid == 0) {
                printf("  -> Subscriber %u found, but not paid.\n", sub_no);
                return VERIFY_NOT_PAID;
            }
            printf("  -> Subscriber %u verified (Tech: %d, Paid: %d)\n", sub_no, tech, database[i].paid);
            return VERIFY_OK;
        }
    }
    
    printf("  -> Subscriber %u not found in database.\n", sub_no);
    return VERIFY_NOT_EXIST;
}

// Send response packet
void sendResponse(int sockfd, struct sockaddr_in client_addr, socklen_t len, 
                  struct AccessPermissionPacket *req, uint16_t packet_type) {
    
    char buffer[sizeof(struct AccessOKPacket)];
    int packet_size = 0;
    
    uint8_t  client_id = req->client_id;
    uint8_t  segment_no = req->segment_no;
    uint8_t  technology = req->technology;
    uint32_t subscriber_no = req->subscriber_no;
    
    switch(packet_type) {
        case PACKET_TYPE_ACC_OK: {
            struct AccessOKPacket res;
            res.start_id = START_OF_PACKET_ID;
            res.client_id = client_id;
            res.packet_type = PACKET_TYPE_ACC_OK;
            res.segment_no = segment_no;
            res.length = 5;
            res.technology = technology;
            res.subscriber_no = subscriber_no;
            res.end_id = END_OF_PACKET_ID;
            memcpy(buffer, &res, sizeof(res));
            packet_size = sizeof(res);
            break;
        }
        case PACKET_TYPE_NOT_PAID: {
            struct NotPaidPacket res;
            res.start_id = START_OF_PACKET_ID;
            res.client_id = client_id;
            res.packet_type = PACKET_TYPE_NOT_PAID;
            res.segment_no = segment_no;
            res.length = 5;
            res.technology = technology;
            res.subscriber_no = subscriber_no;
            res.end_id = END_OF_PACKET_ID;
            memcpy(buffer, &res, sizeof(res));
            packet_size = sizeof(res);
            break;
        }
        case PACKET_TYPE_NOT_EXIST: {
            struct NotExistPacket res;
            res.start_id = START_OF_PACKET_ID;
            res.client_id = client_id;
            res.packet_type = PACKET_TYPE_NOT_EXIST;
            res.segment_no = segment_no;
            res.length = 5;
            res.technology = technology;
            res.subscriber_no = subscriber_no;
            res.end_id = END_OF_PACKET_ID;
            memcpy(buffer, &res, sizeof(res));
            packet_size = sizeof(res);
            break;
        }
    }
    
    sendto(sockfd, buffer, packet_size, 0, (struct sockaddr*)&client_addr, len);
}


int main() {
    loadDatabase();

    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    char buffer[sizeof(struct AccessPermissionPacket)];

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT);

    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", SERVER_PORT);

    while (1) {
        ssize_t n = recvfrom(sockfd, buffer, sizeof(buffer), 0, 
                             (struct sockaddr *)&client_addr, &client_addr_len);
        
        if (n < 0) {
            perror("recvfrom failed");
            continue;
        }

        struct AccessPermissionPacket *req_packet = (struct AccessPermissionPacket *)buffer;
        
        printf("\nReceived Access Request (Seg %d) from Client %d for Sub %u (Tech %d)\n", 
               req_packet->segment_no, req_packet->client_id, req_packet->subscriber_no, req_packet->technology);

        if (req_packet->start_id != START_OF_PACKET_ID || req_packet->end_id != END_OF_PACKET_ID) {
            printf("  -> Corrupt packet (bad start/end ID).\n");
            continue;
        }

        VerifyStatus status = verifySubscriber(req_packet->subscriber_no, req_packet->technology);
        
        switch (status) {
            case VERIFY_OK:
                sendResponse(sockfd, client_addr, client_addr_len, req_packet, PACKET_TYPE_ACC_OK);
                printf("  -> Sent ACC_OK\n");
                break;
            case VERIFY_NOT_PAID:
                sendResponse(sockfd, client_addr, client_addr_len, req_packet, PACKET_TYPE_NOT_PAID);
                printf("  -> Sent NOT_PAID\n");
                break;
            case VERIFY_NOT_EXIST:
                sendResponse(sockfd, client_addr, client_addr_len, req_packet, PACKET_TYPE_NOT_EXIST);
                printf("  -> Sent NOT_EXIST\n");
                break;
        }
    }

    close(sockfd);
    return 0;
}