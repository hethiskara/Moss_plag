// server.c (Assignment 2)
// Kaicheng Luo 07700025177
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "protocol.h"

#define MAX_DB 100

// Load database from file into DB_ENTRY array
int load_database(DB_ENTRY *db, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        perror("fopen Verification_Database.txt");
        return 0;
    }

    int count = 0;
    while (!feof(fp) && count < MAX_DB) {
        char line[128];
        if (!fgets(line, sizeof(line), fp)) break;

        if (sscanf(line, "%15s %2s %d",
                   db[count].subscriber,
                   db[count].technology,
                   &db[count].paid) == 3) {
            count++;
        }
    }

    fclose(fp);
    printf("Loaded %d DB records\n", count);
    return count;
}

// Decide response type: Access_OK / Not_paid / Not_exist
unsigned short decide_response(DB_ENTRY *db, int dbCount,
                               const char *subscriber,
                               const char *technology)
{
    for (int i = 0; i < dbCount; i++) {
        if (strcmp(db[i].subscriber, subscriber) == 0) { // found subscriber
            if (strcmp(db[i].technology, technology) == 0) { // tech match
                return (db[i].paid == 1) ? TYPE_ACC_OK : TYPE_NOT_PAID;
            } else {
                return TYPE_NOT_EXIST; // tech mismatch
            }
        }
    }
    return TYPE_NOT_EXIST; // subscriber not found
}

int main() {
    int sockfd;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t addrLen = sizeof(clientAddr);

    // Load subscriber database
    DB_ENTRY db[MAX_DB];
    int dbCount = load_database(db, "Verification_Database.txt");
    if (dbCount == 0) {
        fprintf(stderr, "No DB entries loaded. Exiting.\n");
        return 1;
    }

    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); exit(1); }

    // Bind to server port: 0.0.0.0:8080
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(SERVER_PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("bind");
        exit(1);
    }

    printf("ASSIGNMENT2 SERVER RUNNING on port %d...\n", SERVER_PORT);

    // Main loop: receive request → determine result → reply
    while (1) {
        ACCESS_PACKET req; //receive request packet
        memset(&req, 0, sizeof(req)); //initialize request packet

        ssize_t n = recvfrom(sockfd, &req, sizeof(req), 0,
                             (struct sockaddr*)&clientAddr, &addrLen); //socket receive function
        if (n <= 0) {
            perror("recvfrom");
            continue;
        }

        printf("\nReceived request: segment=%d, tech=%s, sub=%s\n",
               req.segment, req.technology, req.subscriber);

        // Basic packet validation
        if (req.startID != START_ID || req.endID != END_ID) {
            printf("Invalid packet IDs, ignoring.\n");
            continue;
        }

        // Decide response type
        unsigned short respType =
            decide_response(db, dbCount, req.subscriber, req.technology);

        // Prepare response packet
        ACCESS_PACKET resp;
        memset(&resp, 0, sizeof(resp));
        resp.startID   = START_ID;
        resp.clientID  = CLIENT_ID;
        resp.type      = respType;
        resp.segment   = req.segment;
        resp.length    = req.length;
        strcpy(resp.technology, req.technology);
        strcpy(resp.subscriber, req.subscriber);
        resp.endID     = END_ID;

        // Send response to client
        sendto(sockfd, &resp, sizeof(resp), 0,
               (struct sockaddr*)&clientAddr, addrLen);

        // Log response
        if (respType == TYPE_ACC_OK) {
            printf("Sent Access_OK for %s (%s)\n",
                   resp.subscriber, resp.technology);
        } else if (respType == TYPE_NOT_PAID) {
            printf("Sent Not_paid for %s (%s)\n",
                   resp.subscriber, resp.technology);
        } else if (respType == TYPE_NOT_EXIST) {
            printf("Sent Not_exist for %s (%s)\n",
                   resp.subscriber, resp.technology);
        }
    }

    close(sockfd);
    return 0;
}
