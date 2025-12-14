/* This is the client file that sends packets to the server.
 * Author: Ruiwen Guan
 */
#include "packet.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

#define SERVER_PORT 8080
#define SERVER_IP "127.0.0.1"
#define CLIENT_ID 0x01
#define TIMEOUT_SEC 3
#define MAX_RETRIES 3

/* This function waits for ACK or resend the packet */
int send_and_wait(int sockfd, DataPacket *pkt, struct sockaddr_in *serverAddr)
{
    socklen_t addrLen = sizeof(*serverAddr);
    fd_set readfds;
    struct timeval timeout;

    int retries = 0;
    while (retries < MAX_RETRIES)
    {
        // send again the packet
        ssize_t sent = sendto(
            sockfd,
            pkt,
            sizeof(DataPacket),
            0,
            (struct sockaddr *)serverAddr,
            addrLen);

        if (sent < 0)
        {
            perror("sendto failed");
            exit(1);
        }

        printf("Sent packet #%d (attempt %d)\n", pkt->segNum, retries + 1);
        // Setup timer
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);

        timeout.tv_sec = TIMEOUT_SEC;
        timeout.tv_usec = 0;

        int rv = select(sockfd + 1, &readfds, NULL, NULL, &timeout);

        if (rv == 0)
        {
            printf("ACK timer expired. No response from server.\n");
            retries++;
            continue; // retry
        }
        else if (rv < 0)
        {
            perror("select failed");
            exit(1);
        }
        unsigned char buffer[512];
        ssize_t received = recvfrom(
            sockfd,
            buffer,
            sizeof(buffer),
            0,
            NULL,
            NULL);
        AckPacket *ack = (AckPacket *)buffer;
        RejectPacket *rej = (RejectPacket *)buffer;
        if (ack->type == ACK)
        {
            printf("Received ACK for packet %d\n", ack->segNum);
            return 1;
        }
        else if (ack->type == REJECT)
        {
            printf("Received REJECT (subcode=0x%X) for packet %d\n", rej->subcode, rej->segNum);
            retries++;
        }
    }
    printf("Server does not respond\n");
    return 0;
}

void build_packet(DataPacket *pkt, unsigned char segNum, const char *msg)
{
    memset(pkt, 0, sizeof(DataPacket));

    pkt->startID = START_ID;
    pkt->clientID = CLIENT_ID;
    pkt->type = DATA;
    pkt->segNum = segNum;
    pkt->length = strlen(msg);
    strcpy(pkt->payload, msg);
    pkt->endID = END_ID;
}

int main()
{
    int sockfd;
    struct sockaddr_in serverAddr;
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        perror("Socket failed.");
        return 1;
    }
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, SERVER_IP, &serverAddr.sin_addr);

    DataPacket pkt;
    printf("Round 1: sending all correct packets.\n");
    for (int i = 1; i <= 5; i++)
    {
        char msg[50];
        sprintf(msg, "Hello packet %d", i);

        build_packet(&pkt, i, msg);
        send_and_wait(sockfd, &pkt, &serverAddr);
    }
    printf("Round 2: 1 correct and 4 errors.\n");
    // 1. Correct packet
    build_packet(&pkt, 6, "Round 2 correct packet");
    send_and_wait(sockfd, &pkt, &serverAddr);

    // 2. Length mismatch
    build_packet(&pkt, 7, "Wrong length test");
    pkt.length = 10;
    send_and_wait(sockfd, &pkt, &serverAddr);

    // 3. Out of sequence
    build_packet(&pkt, 9, "Out of sequence test");
    send_and_wait(sockfd, &pkt, &serverAddr);

    // 4. Missing endID
    build_packet(&pkt, 8, "Bad endID");
    pkt.endID = 0xFFF0; // wrong
    send_and_wait(sockfd, &pkt, &serverAddr);

    // 5. Duplicate (segNum 1)
    build_packet(&pkt, 6, "Duplicate test");
    send_and_wait(sockfd, &pkt, &serverAddr);

    close(sockfd);
    return 0;
}