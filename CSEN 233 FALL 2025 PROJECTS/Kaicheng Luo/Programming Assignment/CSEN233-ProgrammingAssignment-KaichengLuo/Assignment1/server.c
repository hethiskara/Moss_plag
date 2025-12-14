// server.c (Assignment 1)
// Kaicheng Luo 07700025177
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "protocol.h"

int main() {
    int sockfd;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t addrLen = sizeof(clientAddr);

    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); exit(1); }

    // Configure server address (0.0.0.0:8080)
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family      = AF_INET;
    serverAddr.sin_port        = htons(SERVER_PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket to server address
    if (bind(sockfd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("bind");
        exit(1);
    }

    printf("SERVER RUNNING on port %d...\n", SERVER_PORT);

    int expectedSegment = 1;   // Next expected segment number

    // Main loop: receive DATA packets and respond
    while (1) {

        DATA_PACKET pkt;
        memset(&pkt, 0, sizeof(pkt));

        // Wait for incoming packet
        ssize_t n = recvfrom(sockfd, &pkt, sizeof(pkt), 0,
                             (struct sockaddr*)&clientAddr, &addrLen);
        if (n <= 0) {
            perror("recvfrom");
            continue;
        }

        printf("\nReceived packet: segment=%d, length=%d\n",
               pkt.segment, pkt.length);

        int errorCode = 0;

        // 1. Missing end ID
        if (pkt.endID != END_ID) {
            errorCode = REJECT_END_MISSING;
        }
        // 2. Length mismatch
        else if (pkt.length != (unsigned char)strlen(pkt.payload)) {
            errorCode = REJECT_LENGTH_MISMATCH;
        }
        // 3. Duplicate packet
        else if (pkt.segment < expectedSegment) {
            errorCode = REJECT_DUPLICATE;
        }
        // 4. Out of sequence
        else if (pkt.segment > expectedSegment) {
            errorCode = REJECT_OUT_OF_SEQUENCE;
        }

        // If any error → send REJECT packet
        if (errorCode != 0) {
            REJECT_PACKET rej;
            rej.startID = START_ID;
            rej.clientID = CLIENT_ID;
            rej.type     = TYPE_REJECT;
            rej.subcode  = errorCode;
            rej.segment  = pkt.segment;
            rej.endID    = END_ID;

            sendto(sockfd, &rej, sizeof(rej), 0,
                   (struct sockaddr*)&clientAddr, addrLen);

            printf("Sent REJECT (subcode=%X) for segment %d\n",
                   errorCode, pkt.segment);
        }
        else {
            // No errors → send ACK
            ACK_PACKET ack;
            memset(&ack, 0, sizeof(ack));
            ack.startID  = START_ID;
            ack.clientID = CLIENT_ID;
            ack.type     = TYPE_ACK;
            ack.segment  = pkt.segment;
            ack.endID    = END_ID;

            sendto(sockfd, &ack, sizeof(ack), 0,
                   (struct sockaddr*)&clientAddr, addrLen);

            printf("Sent ACK for segment %d\n", pkt.segment);

            expectedSegment++;   // Move to next expected packet
        }
    }

    close(sockfd);
    return 0;
}
