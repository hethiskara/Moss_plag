// client.c (Assignment 1)
// Kaicheng Luo 07700025177
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include "protocol.h"

// Build a DATA packet; errorType injects one of the four required errors
void build_data_packet(DATA_PACKET *pkt, int seg,
                       const char *msg, int errorType)
{
    memset(pkt, 0, sizeof(*pkt));

    pkt->startID  = START_ID;
    pkt->clientID = CLIENT_ID;
    pkt->type     = TYPE_DATA;
    pkt->segment  = (unsigned char)seg;
    pkt->length   = (unsigned char)strlen(msg);
    strcpy(pkt->payload, msg);
    pkt->endID    = END_ID;

    // Inject assignment-required errors
    switch (errorType) {
        case 1: // Out of sequence
            pkt->segment = (unsigned char)(seg + 5);
            break;
        case 2: // Length mismatch
            pkt->length = pkt->length + 10;
            break;
        case 3: // Missing end ID
            pkt->endID = 0xFFF0;
            break;
        case 4: // Duplicate segment
            pkt->segment = 1;
            break;
        default:
            break;
    }
}

// Send packet with 3-second timer and up to 3 retries
void send_with_timer(int sockfd, DATA_PACKET *pkt,
                     struct sockaddr_in *serverAddr)
{
    socklen_t addrLen = sizeof(*serverAddr);
    int retries = 0;

    while (retries < 3) {
        printf("\nSending packet: seg=%d, len=%d\n",
               pkt->segment, pkt->length);

        // Send the DATA packet
        sendto(sockfd, pkt, sizeof(*pkt), 0,
               (struct sockaddr*)serverAddr, addrLen);

        // 3-second ACK timer using select()
        fd_set readfds;
        struct timeval tv;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        tv.tv_sec = 3;
        tv.tv_usec = 0;

        int ready = select(sockfd + 1, &readfds, NULL, NULL, &tv);

        // If timeout, retry
        if (ready == 0) {
            printf("Timeout! Retrying... (%d/3)\n", retries + 1);
            retries++;
            continue;
        }

        // Receive server response
        unsigned char buf[1024];
        memset(buf, 0, sizeof(buf));

        ssize_t n = recvfrom(sockfd, buf, sizeof(buf), 0,
                             (struct sockaddr*)serverAddr, &addrLen);
        if (n <= 0) {
            perror("recvfrom");
            retries++;
            continue;
        }

        HEADER *hdr = (HEADER*)buf;

        // Handle ACK
        if (hdr->type == TYPE_ACK) {
            ACK_PACKET *ack = (ACK_PACKET*)buf;
            printf("Received ACK for segment %d\n", ack->segment);
            return;
        }
        // Handle REJECT
        else if (hdr->type == TYPE_REJECT) {
            REJECT_PACKET *rej = (REJECT_PACKET*)buf;
            printf("Received REJECT (subcode=%X), segment=%d\n",
                   rej->subcode, rej->segment);
            return;  // Reject → no retransmission
        }
        else {
            printf("Unknown response type: 0x%X\n", hdr->type);
            retries++;
        }
    }

    printf("Server does not respond\n");
}

int main() {
    int sockfd;
    struct sockaddr_in serverAddr;

    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); exit(1); }

    // Configure server address
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port   = htons(SERVER_PORT);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    printf("CLIENT START\n");

    DATA_PACKET pkt;

    // ---------- First 5 correct packets ----------
    for (int i = 1; i <= 5; i++) {
        build_data_packet(&pkt, i, "Hello", 0);
        send_with_timer(sockfd, &pkt, &serverAddr);
    }

    // ---------- Next 5 packets: 1 correct + 4 errors ----------
    build_data_packet(&pkt, 6,  "Correct",    0); send_with_timer(sockfd, &pkt, &serverAddr);
    build_data_packet(&pkt, 7,  "OOS",        1); send_with_timer(sockfd, &pkt, &serverAddr);
    build_data_packet(&pkt, 8,  "Mismatch",   2); send_with_timer(sockfd, &pkt, &serverAddr);
    build_data_packet(&pkt, 9,  "MissingEnd", 3); send_with_timer(sockfd, &pkt, &serverAddr);
    build_data_packet(&pkt, 10, "Duplicate",  4); send_with_timer(sockfd, &pkt, &serverAddr);

    close(sockfd);
    return 0;
}
